// SC4Mosaic.dll - MOSAIC, the SC4 Mosaic Interface Framework of the Colossus Addon Mod (CAM).
//
//  * City interface (src/city): a toolbar and a status bar instead of the original ones.
//  * Buildings (src/catalogue): every building the player can place, with a search.
//  * Small map (src/map).
//  * Population panel (src/population).
//  * Budget (src/budget) and city ordinances.
//  * Graphs and opinion polls (src/statistics).
//  * Data views (src/dataviews).
//  * Every other window of the game (src/dialogs), also in the region view (src/region).
//  * Settings with the themes (src/themes).
//
// All are drawn with the ImGui service of SC4RenderServices.dll. The game's code is not patched.

#include "city/CityFeature.h"
#include "core/BeforeDrawing.h"
#include "core/Log.h"
#include "core/Settings.h"
#include "core/Ui.h"
#include "population/PopulationFeature.h"
#include "region/RegionFeature.h"
#include "themes/ThemeFeature.h"
#include "version.h"

#include "cIGZFrameWork.h"
#include "cIGZMessage2Standard.h"
#include "cIGZMessageServer2.h"
#include "cIGZMessageTarget2.h"
#include "cRZCOMDllDirector.h"
#include "GZCLSIDDefs.h"
#include "GZServPtrs.h"
#include "cIGZImGuiService.h"
#include "ImGuiServiceIds.h"

#include <memory>
#include <utility>

namespace
{
	constexpr uint32_t kDirectorID = 0x03F6912F;
	constexpr uint32_t kPopulationPanelID = 0xB8BC5ED3;
	constexpr uint32_t kRegionPanelID = 0x3D70813B;
	constexpr uint32_t kCityPanelID = 0x5E3F5DA4;
	constexpr int32_t kCityOrder = 190;         // under the population panel
	constexpr int32_t kPopulationOrder = 200;
	constexpr uint32_t kSettingsPanelID = 0x37820CFB;
	constexpr int32_t kSettingsOrder = 210;     // over the others

	// Each build of the game has a different byte here (from SC4Fix).
	bool IsSupportedGame()
	{
		constexpr uintptr_t kProbeAddress = 0x006E5000;   // source: SC4Fix; SC4SIM uses it too
		constexpr uint8_t kVersion641 = 0x0F;
		return *reinterpret_cast<const volatile uint8_t*>(kProbeAddress) == kVersion641;
	}

	// Sent when a city is completely loaded, and before it closes (source: SC4SIM, src/SimDllDirector.cpp).
	constexpr uint32_t kMessagePostCityInit = 0x26D31EC1;
	constexpr uint32_t kMessagePreCityShutdown = 0x26D31EC2;
	constexpr uint32_t kMessages[] = { kMessagePreCityShutdown, kMessagePostCityInit };
}

class MosaicDllDirector final : public cRZCOMDllDirector, public cIGZMessageTarget2
{
public:
	uint32_t GetDirectorID() const override { return kDirectorID; }

	bool QueryInterface(uint32_t riid, void** ppvObj) override
	{
		if (riid != GZCLSID::kcIGZMessageTarget2) return cRZCOMDllDirector::QueryInterface(riid, ppvObj);
		*ppvObj = static_cast<cIGZMessageTarget2*>(this);
		AddRef();
		return true;
	}
	uint32_t AddRef() override { return cRZCOMDllDirector::AddRef(); }
	uint32_t Release() override { return cRZCOMDllDirector::Release(); }

	bool OnStart(cIGZCOM* pCOM) override
	{
		cRZCOMDllDirector::OnStart(pCOM);
		Log::Open();
		Log::Write(Log::Level::Info, "SC4Mosaic " MOSAIC_VERSION_STR);
		if (!IsSupportedGame())
		{
			Log::Write(Log::Level::Error, "This is not SimCity 4 1.1.641: nothing is installed.");
			return true;
		}
		if (mpFrameWork) mpFrameWork->AddHook(this);
		return true;
	}

	bool PostAppInit() override
	{
		if (!mpFrameWork->GetSystemService(kImGuiServiceID, GZIID_cIGZImGuiService, reinterpret_cast<void**>(&imgui_)))
		{
			imgui_ = nullptr;
			Log::Write(Log::Level::Error, "SC4RenderServices.dll 0.9.2 or later is missing. Install it in the Plugins folder.");
			return true;
		}
		// Half installed is worse than not at all: without PreCityShutdown the windows would read a closed city.
		if (!Install(Settings::Load())) Remove();
		return true;
	}

	bool PreAppShutdown() override
	{
		Remove();
		return true;
	}

	bool DoMessage(cIGZMessage2* message) override
	{
		switch (message->GetType())
		{
		case kMessagePostCityInit:
			SetCity(static_cast<cISC4City*>(static_cast<cIGZMessage2Standard*>(message)->GetVoid1()));
			break;
		case kMessagePreCityShutdown:
			SetCity(nullptr);
			break;
		}
		return true;
	}

private:
	static void OnInit(void* self) { static_cast<MosaicDllDirector*>(self)->ui_->RegisterFont(); }
	static void OnRenderCity(void* self) { static_cast<MosaicDllDirector*>(self)->city_->Render(); }
	static void OnRenderRegion(void* self)
	{
		MosaicDllDirector& director = *static_cast<MosaicDllDirector*>(self);
		if (!director.isCityOpen_) director.region_->Render();
	}
	static void OnRenderSettings(void* self) { static_cast<MosaicDllDirector*>(self)->RenderSettings(); }
	static void OnRenderPopulation(void* self) { static_cast<MosaicDllDirector*>(self)->RenderPopulation(); }

	// Once for every time that MOSAIC was drawn: while a city loads the game draws, but does not come here.
	static void OnBeforeDrawing(void* self)
	{
		MosaicDllDirector& director = *static_cast<MosaicDllDirector*>(self);
		if (!std::exchange(director.isWorkWanted_, false)) return;
		if (director.themes_) director.themes_->Work();
		if (director.city_) director.city_->Work();
		if (director.region_ && !director.isCityOpen_) director.region_->Work();
	}

	void RenderSettings()
	{
		const bool isInCity = city_ && city_->IsShown() && !city_->IsDialogOpen();
		const bool isInRegion = !isCityOpen_ && region_ && region_->IsShown();
		if (isInCity || isInRegion) themes_->Render();
	}

	void RenderPopulation()
	{
		if (city_ && city_->IsNewCity()) return;   // nobody lives there yet
		population_->ShowOwnButton(!city_ || !city_->IsShown());
		population_->Render(city_ && city_->IsShown() ? &city_->Places() : nullptr);
	}

	void SetCity(cISC4City* city)
	{
		isCityOpen_ = city != nullptr;
		if (themes_) themes_->Close();
		if (region_) region_->Close();
		if (city_) city_->SetCity(city);
		if (population_) population_->SetCity(city);
	}

	bool Install(const Settings& settings)
	{
		const auto askForWork = [this] { isWorkWanted_ = true; };
		ui_ = std::make_unique<Ui>(*imgui_, settings.scale);
		themes_ = std::make_unique<Themes::Feature>(*ui_, Themes::Parse(settings.theme), Theme::ParseEdge(settings.bars), askForWork);
		if (settings.populationPanelEnabled)
			population_ = std::make_unique<Population::Feature>(*ui_, settings.populationPanelStartsOpen);
		if (settings.cityInterfaceEnabled)
			city_ = std::make_unique<City::Feature>(*ui_, *imgui_, themes_->Icons(), askForWork, [this] { if (population_) population_->Toggle(); },
				[this] { themes_->Toggle(); });
		if (settings.regionInterfaceEnabled) region_ = std::make_unique<Region::Feature>(*ui_, *imgui_, themes_->Icons(), askForWork, [this] { themes_->Toggle(); });
		if (!beforeDrawing_.Start(*mpFrameWork, &OnBeforeDrawing, this))
		{
			Log::Write(Log::Level::Error, "The game gives no turn before drawing: nothing is installed.");
			return false;
		}
		if (!FollowCities())
		{
			Log::Write(Log::Level::Error, "The game's messages could not be followed: nothing is installed.");
			return false;
		}
		const bool installed = (!region_ || Register("Region view", kRegionPanelID, kCityOrder, &OnRenderRegion)) &&
			(!city_ || Register("City interface", kCityPanelID, kCityOrder, &OnRenderCity)) &&
			(!population_ || Register("Population panel", kPopulationPanelID, kPopulationOrder, &OnRenderPopulation)) &&
			((!city_ && !region_) || Register("Settings", kSettingsPanelID, kSettingsOrder, &OnRenderSettings));
		return installed;
	}

	bool Register(const char* name, uint32_t id, int32_t order, void (*render)(void*))
	{
		ImGuiPanelDesc panel{};
		panel.id = id;
		panel.order = order;
		panel.visible = true;
		panel.on_init = &OnInit;
		panel.on_render = render;
		panel.data = this;
		const bool registered = imgui_->RegisterPanel(panel);
		Log::Write(registered ? Log::Level::Info : Log::Level::Error, "%s: %s (ImGui service %u).", name,
			registered ? "installed" : "refused by the ImGui service", imgui_->GetApiVersion());
		return registered;
	}

	bool FollowCities()
	{
		const cIGZMessageServer2Ptr messages;
		if (!messages) return false;
		for (const uint32_t message : kMessages) if (!messages->AddNotification(this, message)) return false;
		return true;
	}

	void Remove()
	{
		if (!imgui_) return;
		beforeDrawing_.Stop(*mpFrameWork);
		const cIGZMessageServer2Ptr messages;
		if (messages) for (const uint32_t message : kMessages) messages->RemoveNotification(this, message);
		imgui_->UnregisterPanel(kCityPanelID);
		imgui_->UnregisterPanel(kPopulationPanelID);
		imgui_->UnregisterPanel(kRegionPanelID);
		imgui_->UnregisterPanel(kSettingsPanelID);
		if (city_) city_->ReleaseTextures();
		if (region_) region_->Close();
		region_.reset();
		city_.reset();
		population_.reset();
		themes_.reset();
		if (ui_) ui_->ReleaseFonts();
		ui_.reset();
		imgui_->Release();
		imgui_ = nullptr;
	}

	cIGZImGuiService* imgui_ = nullptr;
	std::unique_ptr<Ui> ui_;
	std::unique_ptr<Themes::Feature> themes_;
	std::unique_ptr<Population::Feature> population_;
	std::unique_ptr<City::Feature> city_;
	std::unique_ptr<Region::Feature> region_;
	BeforeDrawing beforeDrawing_;
	bool isWorkWanted_ = false;
	bool isCityOpen_ = false;
};

cRZCOMDllDirector* RZGetCOMDllDirector()
{
	static MosaicDllDirector director;
	return &director;
}
