#include "catalogue/CatalogueFeature.h"

#include <Windows.h>

namespace
{
	// A frame at 60 per second has 16 ms: reading must not make the game stutter.
	constexpr uint32_t kReadingMilliseconds = 3;
	constexpr uint32_t kReadingMillisecondsWhenOpen = 12;
	constexpr uint64_t kUpdateMilliseconds = 500;
}

void Catalogue::Feature::SetCity(cISC4City*)
{
	reader_.Stop();
	panel_.Close();
	panel_.Invalidate();
	textures_.Clear();
	started_ = false;
	nextUpdate_ = 0;
}

void Catalogue::Feature::Toggle(Category category)
{
	if (panel_.IsOpen() && panel_.Shown() == category) panel_.Close();
	else panel_.Open(category);
}

std::optional<Catalogue::Panel::Choice> Catalogue::Feature::Render(const City::Texts& texts, const IconSet& icons, Population::NumberStyle style,
	float reserved, float bottom, float scale)
{
	return panel_.Draw(reader_.Content(), reader_.IsComplete(), texts, icons, [this](uint32_t icon) { return textures_.Get(icon); },
		style, reserved, bottom, scale);
}

void Catalogue::Feature::Work(cISC4City& city, bool everythingUnlocked)
{
	if (!started_) reader_.Start(city);
	started_ = true;
	const bool added = reader_.Advance(city, panel_.IsOpen() ? kReadingMillisecondsWhenOpen : kReadingMilliseconds);
	if (added && reader_.IsComplete()) panel_.Invalidate();
	if (!panel_.IsOpen()) return;
	textures_.LoadWanted();
	const uint64_t now = GetTickCount64();
	if (now < nextUpdate_) return;
	nextUpdate_ = now + kUpdateMilliseconds;
	if (reader_.UpdateAvailability(city, everythingUnlocked) || !reader_.IsComplete()) panel_.Invalidate();
}

bool Catalogue::Feature::MayUse(cISC4City& city, Use use, uint32_t id, bool everythingUnlocked)
{
	if (reader_.UpdateAvailability(city, everythingUnlocked)) panel_.Invalidate();
	return reader_.IsAvailable(use, id);
}
