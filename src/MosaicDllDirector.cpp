// SC4Mosaic.dll - MOSAIC, the SC4 Mosaic Interface Framework of the Colossus Addon Mod (CAM).
//
// Version 0.1.0:
//  * Population panel (src/population), drawn with the ImGui service of SC4RenderServices.dll.
//
// The game's own windows are not touched: the panel is drawn over them.

#include "core/Log.h"
#include "core/Settings.h"
#include "population/PopulationPanel.h"
#include "population/PopulationReader.h"
#include "version.h"

#include "cIGZFrameWork.h"
#include "cIGZMessage2Standard.h"
#include "cIGZMessageServer2.h"
#include "cIGZMessageTarget2.h"
#include "cISC4City.h"
#include "cRZCOMDllDirector.h"
#include "GZCLSIDDefs.h"
#include "GZServPtrs.h"
#include "imgui.h"
#include "cIGZImGuiService.h"
#include "ImGuiServiceIds.h"

#include <Windows.h>
#include <algorithm>
#include <filesystem>
#include <memory>

namespace
{
	constexpr uint32_t kDirectorID = 0x03F6912F;
	constexpr uint32_t kPopulationPanelID = 0xB8BC5ED3;
	constexpr uint32_t kFontID = 0x0AD7DDF8;
	constexpr int32_t kPanelOrder = 200;
	constexpr float kFontSize = 17.0f;
	constexpr float kDesignHeight = 1080.0f;   // the panel's sizes are made for a window this high
	constexpr ULONGLONG kRefreshMilliseconds = 1000;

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
	constexpr uint32_t kMessages[] = { kMessagePostCityInit, kMessagePreCityShutdown };

	wchar_t WindowsSeparator(LCTYPE type)
	{
		wchar_t text[8]{};
		return GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, type, text, 8) == 2 ? text[0] : L'\0';
	}

	// Segoe UI comes with Windows and is not shipped with the mod. Without it (Linux) the service's own font is used.
	bool RegisterSystemFont(cIGZImGuiService& imgui)
	{
		char windows[MAX_PATH]{};
		if (GetWindowsDirectoryA(windows, MAX_PATH) == 0) return false;
		const std::filesystem::path font = std::filesystem::path(windows) / "Fonts" / "segoeui.ttf";
		std::error_code error;
		return std::filesystem::exists(font, error) && imgui.RegisterFont(kFontID, font.string().c_str(), kFontSize);
	}

	class PopulationFeature
	{
	public:
		PopulationFeature(cIGZImGuiService& imgui, const Settings& settings)
			: imgui_(imgui), panel_(settings.populationPanelStartsOpen), scale_(settings.scale),
			style_(Population::ChooseNumberStyle(WindowsSeparator(LOCALE_STHOUSAND), WindowsSeparator(LOCALE_SDECIMAL)))
		{
		}

		// Not in a destructor: when the game quits after an error, the service may be gone before this DLL's objects.
		void ReleaseFont()
		{
			if (hasFont_) imgui_.UnregisterFont(kFontID);
			hasFont_ = false;
		}

		PopulationFeature(const PopulationFeature&) = delete;
		PopulationFeature& operator=(const PopulationFeature&) = delete;

		// Called by the ImGui service on the game's own thread: once before the first frame, then every frame.
		static void OnInit(void* self) { static_cast<PopulationFeature*>(self)->Init(); }
		static void OnRender(void* self) { static_cast<PopulationFeature*>(self)->Render(); }

		// nullptr when no city is open.
		void SetCity(cISC4City* city)
		{
			city_ = city;
			nextRefresh_ = 0;
			ready_ = false;
			if (city) texts_ = Population::LoadTexts();
		}

	private:
		// The service takes fonts only from here on: while the game starts, ImGui is not there yet.
		void Init()
		{
			hasFont_ = RegisterSystemFont(imgui_);
			Log::Write(Log::Level::Info, "Population panel: font %s.", hasFont_ ? "Segoe UI" : "default");
		}

		void Render()
		{
			if (!city_) return;
			Refresh(*city_);
			if (!ready_) return;
			const float automatic = std::clamp(ImGui::GetIO().DisplaySize.y / kDesignHeight, 0.75f, 3.0f);
			ImFont* const font = hasFont_ ? static_cast<ImFont*>(imgui_.GetFont(kFontID)) : nullptr;
			if (font) ImGui::PushFont(font, 0.0f);
			panel_.Draw(view_, texts_, scale_ > 0.0f ? scale_ : automatic);
			if (font) ImGui::PopFont();
		}

		void Refresh(cISC4City& city)
		{
			const ULONGLONG now = GetTickCount64();
			if (now < nextRefresh_) return;
			nextRefresh_ = now + kRefreshMilliseconds;
			Population::Data data;
			if (!Population::ReadCity(city, data)) return;
			view_ = Population::BuildView(data, style_);
			if (!ready_) Log::Write(Log::Level::Info, "Population panel: first data read, %d residents, age data %s.",
				data.population, view_.ages.empty() ? "missing" : "present");
			ready_ = true;
		}

		cIGZImGuiService& imgui_;
		Population::Panel panel_;
		Population::Texts texts_ = Population::EnglishTexts();
		Population::View view_;
		cISC4City* city_ = nullptr;
		ULONGLONG nextRefresh_ = 0;
		bool ready_ = false;
		bool hasFont_ = false;
		float scale_;
		Population::NumberStyle style_;
	};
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
		const Settings settings = Settings::Load();
		if (!settings.populationPanelEnabled)
		{
			Log::Write(Log::Level::Info, "Population panel: off in SC4Mosaic.ini.");
			return true;
		}
		if (!mpFrameWork->GetSystemService(kImGuiServiceID, GZIID_cIGZImGuiService, reinterpret_cast<void**>(&imgui_)))
		{
			imgui_ = nullptr;
			Log::Write(Log::Level::Error, "Population panel: SC4RenderServices.dll 0.9.2 or later is missing. "
				"Install it in the Plugins folder.");
			return true;
		}
		InstallPopulationPanel(settings);
		return true;
	}

	bool PreAppShutdown() override
	{
		if (!imgui_) return true;
		RemovePopulationPanel();
		imgui_->Release();
		imgui_ = nullptr;
		return true;
	}

	bool DoMessage(cIGZMessage2* message) override
	{
		if (!population_) return true;
		if (message->GetType() == kMessagePostCityInit)
			population_->SetCity(static_cast<cISC4City*>(static_cast<cIGZMessage2Standard*>(message)->GetVoid1()));
		else if (message->GetType() == kMessagePreCityShutdown)
			population_->SetCity(nullptr);
		return true;
	}

private:
	void InstallPopulationPanel(const Settings& settings)
	{
		population_ = std::make_unique<PopulationFeature>(*imgui_, settings);
		ImGuiPanelDesc panel{};
		panel.id = kPopulationPanelID;
		panel.order = kPanelOrder;
		panel.visible = true;
		panel.on_init = &PopulationFeature::OnInit;
		panel.on_render = &PopulationFeature::OnRender;
		panel.data = population_.get();
		const bool installed = imgui_->RegisterPanel(panel) && FollowCities();
		// Half installed is worse than not at all: without PreCityShutdown the panel would read a closed city.
		if (!installed) RemovePopulationPanel();
		Log::Write(installed ? Log::Level::Info : Log::Level::Error, "Population panel: %s (ImGui service %u).",
			installed ? "installed" : "could not be installed", imgui_->GetApiVersion());
	}

	void RemovePopulationPanel()
	{
		if (!population_) return;
		const cIGZMessageServer2Ptr messages;
		if (messages) for (const uint32_t message : kMessages) messages->RemoveNotification(this, message);
		imgui_->UnregisterPanel(kPopulationPanelID);
		population_->ReleaseFont();
		population_.reset();
	}

	bool FollowCities()
	{
		const cIGZMessageServer2Ptr messages;
		if (!messages) return false;
		for (const uint32_t message : kMessages) if (!messages->AddNotification(this, message)) return false;
		return true;
	}

	cIGZImGuiService* imgui_ = nullptr;
	std::unique_ptr<PopulationFeature> population_;
};

cRZCOMDllDirector* RZGetCOMDllDirector()
{
	static MosaicDllDirector director;
	return &director;
}
