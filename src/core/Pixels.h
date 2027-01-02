// What the pixels of a picture of the game say. No game here, so the tests can run it.
#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

// The four sides of a part of a picture.
struct PixelArea { int32_t left = 0, top = 0, right = 0, bottom = 0; bool operator==(const PixelArea&) const = default; };

// The smallest part with every pixel of `area` that can be seen. It looks from the edges inwards, so it is fast when little of
// the picture is transparent. Nothing when none can be seen.
template<class IsSeen> std::optional<PixelArea> FindSeen(PixelArea area, IsSeen isSeen)
{
	const auto rowHas = [&](int32_t y) { for (int32_t x = area.left; x < area.right; ++x) if (isSeen(x, y)) return true; return false; };
	const auto columnHas = [&](int32_t x) { for (int32_t y = area.top; y < area.bottom; ++y) if (isSeen(x, y)) return true; return false; };
	while (area.top < area.bottom && !rowHas(area.top)) ++area.top;
	if (area.top >= area.bottom || area.left >= area.right) return {};
	while (!rowHas(area.bottom - 1)) --area.bottom;
	while (!columnHas(area.left)) ++area.left;
	while (!columnHas(area.right - 1)) --area.right;
	return area;
}

constexpr uint32_t kNoPixel = 0x00FF00FF;   // magenta, transparent

// Corrects the alpha of an image in a format that has some. The colours are 0xAABBGGRR.
inline void CompleteAlpha(std::vector<uint32_t>& colours)
{
	uint32_t highest = 0;
	for (const uint32_t colour : colours) highest = std::max(highest, colour >> 24);
	if (highest == 255 || colours.empty()) return;
	// An invisible area to click on, such as the one over the headlines. In other images without any alpha, it was forgotten.
	if (highest == 0 && std::all_of(colours.begin(), colours.end(), [&](uint32_t colour) { return colour == colours.front(); })) return;
	// Formats with one bit of it give 0x84 for opaque (0x008260C0).
	for (uint32_t& colour : colours)
		if (colour != kNoPixel && (highest == 0 || colour >> 24 != 0)) colour |= 0xFF000000u;
}
