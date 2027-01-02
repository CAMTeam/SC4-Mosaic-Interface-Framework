#include "core/Ui.h"
#include "core/Log.h"

#include "imgui.h"
#include "cIGZImGuiService.h"

#include <Windows.h>
#include <algorithm>
#include <filesystem>

namespace
{
	constexpr uint32_t kFontID = 0x0AD7DDF8;   // of the first one in the service, and those of themes follow
	constexpr float kFontSize = 17.0f;
	constexpr float kDesignHeight = 1080.0f;   // the sizes of the windows are made for a game window this high

	// Segoe UI comes with Windows and is not shipped with the mod. Without it (Linux) the service's own font is used.
	constexpr const char* kFontFile = "segoeui.ttf";

	std::string WindowsFont(const std::string& file)
	{
		char windows[MAX_PATH]{};
		if (GetWindowsDirectoryA(windows, MAX_PATH) == 0) return {};
		const std::filesystem::path font = std::filesystem::path(windows) / "Fonts" / file;
		std::error_code error;
		return std::filesystem::is_regular_file(font, error) ? font.string() : std::string();
	}
}

uint32_t Ui::Register(const std::string& file)
{
	if (const auto found = fonts_.find(file); found != fonts_.end()) return found->second;
	const std::string path = WindowsFont(file);
	const uint32_t id = kFontID + static_cast<uint32_t>(fonts_.size());
	if (path.empty() || !service_.RegisterFont(id, path.c_str(), kFontSize)) return 0;
	return fonts_[file] = id;
}

void Ui::UseFont(const std::string& file)
{
	wanted_ = file;
	if (!isReady_) return;   // RegisterFont comes later
	uint32_t font = wanted_.empty() ? 0 : Register(wanted_);
	if (!wanted_.empty() && font == 0) Log::Write(Log::Level::Warning, "The font %s of the theme was not found.", wanted_.c_str());
	if (font == 0) font = Register(kFontFile);
	if (font == font_) return;
	if (Font()) fontBefore_ = font_;
	font_ = font;
}

void Ui::RegisterFont()
{
	if (isReady_) return;   // every window asks, the first one does it
	isReady_ = true;
	UseFont(wanted_);
}

void Ui::ReleaseFonts()
{
	for (const auto& [file, id] : fonts_) service_.UnregisterFont(id);
	fonts_.clear();
	font_ = fontBefore_ = 0;
}

float Ui::Scale() const
{
	return scale_ > 0.0f ? scale_ : std::clamp(ImGui::GetIO().DisplaySize.y / kDesignHeight, 0.75f, 3.0f);
}

ImFont* Ui::Font() const
{
	for (const uint32_t id : { font_, fontBefore_ })
		if (void* const font = id != 0 ? service_.GetFont(id) : nullptr) return static_cast<ImFont*>(font);
	return nullptr;
}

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
