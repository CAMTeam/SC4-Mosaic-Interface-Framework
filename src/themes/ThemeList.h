// The themes that the player can choose. No game and no ImGui windows here, so the tests can run it.
#pragma once
#include "city/Places.h"
#include "core/ThemeFile.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Themes
{
	constexpr uint32_t kStandard = 0;   // MOSAIC without a theme

	struct Entry
	{
		uint32_t id = kStandard;        // the Instance of its text
		Theme::File file;
	};

	// Puts MOSAIC first and the others in the order of their names. One without a name gets its number.
	// The same one can be there twice, when two plugins have it.
	std::vector<Entry> Arrange(std::vector<Entry> found);
	// The entry with this number, or that of MOSAIC when the theme is not there any more. `themes` is from Arrange.
	const Entry& Find(const std::vector<Entry>& themes, uint32_t id);

	// As in SC4Mosaic_Choices.ini.
	std::string Written(uint32_t id);
	uint32_t Parse(std::string_view written);

	// A place for a button of this size in a corner of the screen, without the windows in `taken`. It stays at `last` as long as
	// that is free.
	City::Box FreeCorner(std::span<const City::Box> taken, const std::optional<City::Box>& last, float width, float height, float size, float gap);
}
