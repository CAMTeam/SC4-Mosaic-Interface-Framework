#include "core/Ui.h"
#include "core/Log.h"

#include "imgui.h"
#include "cIGZImGuiService.h"

#include <Windows.h>
#include <algorithm>
#include <filesystem>

namespace
{
	constexpr uint32_t kFontID = 0x0AD7DDF8;
	constexpr float kFontSize = 17.0f;
	constexpr float kDesignHeight = 1080.0f;   // the sizes of the windows are made for a game window this high

	// Segoe UI comes with Windows and is not shipped with the mod. Without it (Linux) the service's own font is used.
	constexpr const char* kFontFile = "segoeui.ttf";

	bool RegisterWindowsFont(cIGZImGuiService& service, const std::string& file)
	{
		char windows[MAX_PATH]{};
		if (GetWindowsDirectoryA(windows, MAX_PATH) == 0) return false;
		const std::filesystem::path font = std::filesystem::path(windows) / "Fonts" / file;
		std::error_code error;
		return std::filesystem::is_regular_file(font, error) && service.RegisterFont(kFontID, font.string().c_str(), kFontSize);
	}
}

void Ui::RegisterFont()
{
	if (asked_) return;   // every window asks, the first one does it
	asked_ = true;
	hasFont_ = !font_.empty() && RegisterWindowsFont(service_, font_);
	if (!font_.empty() && !hasFont_) Log::Write(Log::Level::Warning, "The font %s of the theme was not found.", font_.c_str());
	if (!hasFont_)
	{
		font_ = kFontFile;
		hasFont_ = RegisterWindowsFont(service_, font_);
	}
	Log::Write(Log::Level::Info, "Font %s.", hasFont_ ? font_.c_str() : "default");
}

void Ui::ReleaseFont()
{
	if (hasFont_) service_.UnregisterFont(kFontID);
	hasFont_ = false;
}

float Ui::Scale() const
{
	return scale_ > 0.0f ? scale_ : std::clamp(ImGui::GetIO().DisplaySize.y / kDesignHeight, 0.75f, 3.0f);
}

ImFont* Ui::Font() const { return hasFont_ ? static_cast<ImFont*>(service_.GetFont(kFontID)) : nullptr; }

FontScope::FontScope(const Ui& ui) : pushed_(false)
{
	if (ImFont* const font = ui.Font())
	{
		ImGui::PushFont(font, 0.0f);
		pushed_ = true;
	}
}

FontScope::~FontScope()
{
	if (pushed_) ImGui::PopFont();
}
