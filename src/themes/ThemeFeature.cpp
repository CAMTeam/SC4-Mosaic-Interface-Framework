#include "themes/ThemeFeature.h"
#include "city/StatusReader.h"
#include "core/Log.h"
#include "core/Settings.h"
#include "themes/ThemeReader.h"

#include <utility>

Themes::Feature::Feature(Ui& ui, uint32_t chosen, Theme::Edge bars, std::function<void()> askForWork)
	: ui_(ui), askForWork_(std::move(askForWork)), texts_(City::LoadTexts()), themes_(Arrange(ReadAll())), bars_(bars)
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
	Theme::layout = Theme::With(theme.file.layout, bars_);
	ui_.UseFont(theme.file.font);
	icons_.Reset();
	ReplaceIcons(icons_, theme.id);
	Log::Write(Log::Level::Info, "Theme: %s.", theme.file.name.c_str());
}

void Themes::Feature::Render()
{
	const FontScope font(ui_);
	const Panel::Choice clicked = panel_.Draw(themes_, chosen_, bars_, texts_, ui_.Scale());
	if (clicked.theme.value_or(chosen_) == chosen_ && clicked.bars.value_or(bars_) == bars_) return;
	wanted_ = clicked;
	askForWork_();
}

void Themes::Feature::Work()
{
	const Panel::Choice wanted = std::exchange(wanted_, {});
	bool isKept = true;
	if (wanted.bars)
	{
		bars_ = *wanted.bars;
		Theme::layout = Theme::With(Find(themes_, chosen_).file.layout, bars_);
		isKept = Settings::SaveBars(std::string(Theme::Written(bars_)));
	}
	if (wanted.theme)
	{
		Use(*wanted.theme);
		isKept = Settings::SaveTheme(Written(chosen_)) && isKept;
	}
	if (!isKept) Log::Write(Log::Level::Warning, "SC4Mosaic_Choices.ini cannot be written: the choice is not kept for the next start.");
}
