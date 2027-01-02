#include "map/MapModel.h"

#include <algorithm>
#include <utility>

namespace
{
	struct Rgb
	{
		float red, green, blue;
	};

	constexpr Rgb kLow{ 74, 104, 58 }, kHigh{ 150, 138, 112 }, kShallow{ 70, 130, 170 }, kDeep{ 24, 62, 104 };
	constexpr Rgb kNetwork{ 207, 207, 197 };   // the game's own colour for them, 0x007A87F7
	constexpr float kHighGround = 400.0f;      // metres, where the colour of the ground stops changing
	constexpr float kDeepWater = 40.0f;

	// The same colours as the zone buttons of the toolbar.
	constexpr std::array<Rgb, 16> kZones = { {
		{ -1, 0, 0 }, { 143, 217, 127 }, { 76, 185, 68 }, { 31, 122, 44 }, { 143, 184, 240 }, { 76, 140, 224 }, { 36, 88, 168 },
		{ 240, 224, 136 }, { 224, 176, 48 }, { 168, 120, 24 }, { 120, 110, 90 }, { 190, 190, 200 }, { 150, 170, 190 },
		{ 170, 150, 190 }, { 138, 106, 74 }, { 236, 236, 236 } } };

	Rgb Mix(const Rgb& a, const Rgb& b, float part)
	{
		part = std::clamp(part, 0.0f, 1.0f);
		return { a.red + (b.red - a.red) * part, a.green + (b.green - a.green) * part, a.blue + (b.blue - a.blue) * part };
	}

	uint32_t Pack(const Rgb& colour, float light)
	{
		const auto byte = [light](float value) { return static_cast<uint32_t>(std::clamp(value * light, 0.0f, 255.0f)); };
		return byte(colour.red) | byte(colour.green) << 8 | byte(colour.blue) << 16 | 0xFF000000u;
	}
}

uint32_t Map::ColourOf(const Cell& cell)
{
	if (cell.waterDepth > 0.0f) return Pack(Mix(kShallow, kDeep, cell.waterDepth / kDeepWater), 1.0f);
	if (cell.network) return Pack(kNetwork, 1.0f);
	if (cell.zone > 0 && cell.zone < static_cast<int32_t>(kZones.size())) return Pack(kZones[static_cast<std::size_t>(cell.zone)], 1.0f);
	const float light = std::clamp(1.0f + cell.slope * 0.03f, 0.7f, 1.3f);
	return Pack(Mix(kLow, kHigh, cell.height / kHighGround), light);
}

// As the original map does, 0x007A7325 to 0x007A734E, and back.
Map::Point Map::MapToCity(Point map, uint32_t turn)
{
	float x = map.x - 0.5f, y = map.y - 0.5f;
	if (turn & 1) { std::swap(x, y); x = -x; }
	if (turn & 2) { x = -x; y = -y; }
	return { x + 0.5f, y + 0.5f };
}

Map::Point Map::CityToMap(Point city, uint32_t turn)
{
	float x = city.x - 0.5f, y = city.y - 0.5f;
	if (turn & 2) { x = -x; y = -y; }
	if (turn & 1) { x = -x; std::swap(x, y); }
	return { x + 0.5f, y + 0.5f };
}

void Map::Picture::Reset(uint32_t width, uint32_t height)
{
	width_ = width;
	height_ = height;
	next_ = 0;
	pixels_.assign(static_cast<std::size_t>(width) * height, 0xFF000000u);
}

std::vector<uint32_t> Map::Mix(const std::vector<uint32_t>& city, uint32_t width, uint32_t height, const std::vector<uint32_t>& data, uint32_t dataWidth, uint32_t dataHeight)
{
	std::vector<uint32_t> mixed;
	mixed.reserve(data.size());
	for (uint32_t y = 0; y < dataHeight; ++y)
		for (uint32_t x = 0; x < dataWidth; ++x)
		{
			const uint32_t over = data[std::size_t(y) * dataWidth + x];
			const uint32_t under = city[std::size_t(y * height / dataHeight) * width + x * width / dataWidth];
			const uint32_t rest = 256 - (over >> 24);
			uint32_t pixel = 0xFF000000u;
			for (const int shift : { 0, 8, 16 })
				pixel |= std::min(((under >> shift & 0xFF) * rest + 128) / 256 + (over >> shift & 0xFF), 255u) << shift;
			mixed.push_back(pixel);
		}
	return mixed;
}
