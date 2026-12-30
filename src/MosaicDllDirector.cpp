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
#include "cISC4App.h"
#include "cISC4City.h"
#include "cRZCOMDllDirector.h"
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
	constexpr uint32_t kDirectorID = 0xB6E2574D;
	constexpr uint32_t kPopulationPanelID = 0x3D90C8F1;
	constexpr uint32_t kFontID = 0x8A47E15B;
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

	// The thousands separator of the player's Windows. ',' when it is not plain ASCII, which the panel's font may lack.
	char ThousandsSeparator()
	{
		wchar_t text[8]{};
		if (GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_STHOUSAND, text, 8) == 2 && text[0] > L' ' && text[0] < 0x7F)
			return static_cast<char>(text[0]);
		return ',';
	}

	class PopulationFeature
	{
	public:
		explicit PopulationFeature(const Settings& settings)
			: panel_(settings.populationPanelStartsOpen), scale_(settings.scale), separator_(ThousandsSeparator())
		{
		}

		// Called by the ImGui service every frame, on the game's own thread.
		static void OnRender(void* self) { static_cast<PopulationFeature*>(self)->Render(); }

	private:
		void Render()
		{
			const cISC4AppPtr app;
			cISC4City* const city = app ? app->GetCity() : nullptr;
			if (city != city_)
			{
				city_ = city;
				nextRefresh_ = 0;
				ready_ = false;
				if (city) texts_ = Population::LoadTexts();
			}
			if (!city) return;
			Refresh(*city);
			if (!ready_) return;
			const float automatic = std::clamp(ImGui::GetIO().DisplaySize.y / kDesignHeight, 0.75f, 3.0f);
			panel_.Draw(view_, texts_, scale_ > 0.0f ? scale_ : automatic);
		}

		void Refresh(cISC4City& city)
		{
			const ULONGLONG now = GetTickCount64();
			if (now < nextRefresh_) return;
			nextRefresh_ = now + kRefreshMilliseconds;
			Population::Data data;
			if (!reader_.Read(city, data)) return;
			view_ = Population::BuildView(data, separator_);
			if (!ready_) Log::Write(Log::Level::Info, "Population panel: first data read, %d residents, age data %s.",
				data.population, view_.ages.empty() ? "missing" : "present");
			ready_ = true;
		}

		Population::Panel panel_;
		Population::Reader reader_;
		Population::Texts texts_ = Population::EnglishTexts();
		Population::View view_;
		const cISC4City* city_ = nullptr;   // only compared, never used: the city may be gone
		ULONGLONG nextRefresh_ = 0;
		bool ready_ = false;
		float scale_;
		char separator_;
	};
}

class MosaicDllDirector final : public cRZCOMDllDirector
{
public:
	uint32_t GetDirectorID() const override { return kDirectorID; }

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
		imgui_->UnregisterPanel(kPopulationPanelID);
		if (hasFont_) imgui_->UnregisterFont(kFontID);
		imgui_->Release();
		imgui_ = nullptr;
		population_.reset();
		return true;
	}

private:
	void InstallPopulationPanel(const Settings& settings)
	{
		hasFont_ = RegisterSystemFont();
		population_ = std::make_unique<PopulationFeature>(settings);
		ImGuiPanelDesc panel{};
		panel.id = kPopulationPanelID;
		panel.order = kPanelOrder;
		panel.visible = true;
		panel.on_render = &PopulationFeature::OnRender;
		panel.data = population_.get();
		panel.fontId = hasFont_ ? kFontID : 0;
		const bool installed = imgui_->RegisterPanel(panel);
		Log::Write(installed ? Log::Level::Info : Log::Level::Error, "Population panel: %s (ImGui service %u, font %s).",
			installed ? "installed" : "refused by the ImGui service", imgui_->GetApiVersion(), hasFont_ ? "Segoe UI" : "default");
	}

	// Segoe UI comes with Windows and is not shipped with the mod. Without it (Linux) the service's own font is used.
	bool RegisterSystemFont()
	{
		char windows[MAX_PATH]{};
		if (GetWindowsDirectoryA(windows, MAX_PATH) == 0) return false;
		const std::filesystem::path font = std::filesystem::path(windows) / "Fonts" / "segoeui.ttf";
		std::error_code error;
		return std::filesystem::exists(font, error) && imgui_->RegisterFont(kFontID, font.string().c_str(), kFontSize);
	}

	cIGZImGuiService* imgui_ = nullptr;
	std::unique_ptr<PopulationFeature> population_;
	bool hasFont_ = false;
};

cRZCOMDllDirector* RZGetCOMDllDirector()
{
	static MosaicDllDirector director;
	return &director;
}
