#include "themes/ThemeFeature.h"
#include "city/StatusReader.h"
#include "core/Log.h"
#include "core/Settings.h"
#include "themes/ThemeReader.h"

#include <utility>

Themes::Feature::Feature(Ui& ui, uint32_t chosen, std::function<void()> askForWork)
	: ui_(ui), askForWork_(std::move(askForWork)), texts_(City::LoadTexts()), themes_(Arrange(ReadAll()))
{
	if (Find(themes_, chosen).id != chosen) Log::Write(Log::Level::Warning, "The chosen theme %s is not installed any more.", Written(chosen).c_str());
	Use(chosen);
}

// The colours and the layout are read in every frame, so all windows follow. Pictures of the game that were made dark or
// light are read again after a moment (Dialogs::Pictures).
void Themes::Feature::Use(uint32_t id)
{
	const Entry& theme = Find(themes_, id);
	chosen_ = theme.id;
	Theme::palette = theme.file.palette;
	Theme::layout = theme.file.layout;
	ui_.UseFont(theme.file.font);
	icons_.Reset();
	ReplaceIcons(icons_, theme.id);
	Log::Write(Log::Level::Info, "Theme: %s.", theme.file.name.c_str());
}

void Themes::Feature::Render()
{
	const FontScope font(ui_);
	const std::optional<uint32_t> clicked = panel_.Draw(themes_, chosen_, texts_, ui_.Scale());
	if (!clicked || *clicked == chosen_) return;
	wanted_ = clicked;
	askForWork_();
}

void Themes::Feature::RenderButton(std::span<const City::Box> taken)
{
	const FontScope font(ui_);
	panel_.DrawButton(icons_, texts_, taken, ui_.Scale());
}

void Themes::Feature::Work()
{
	const std::optional<uint32_t> wanted = std::exchange(wanted_, std::nullopt);
	if (!wanted) return;
	Use(*wanted);
	if (!Settings::SaveTheme(Written(chosen_))) Log::Write(Log::Level::Warning, "SC4Mosaic_Choices.ini cannot be written: the theme is not kept for the next start.");
}
