// The small map: the colour of each cell and where things are on it. No game and no ImGui here, so the tests can run it.
#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace Map
{
	struct Cell
	{
		float height = 0.0f;       // metres over the sea
		float waterDepth = 0.0f;
		float slope = 0.0f;        // difference of height to the next cell to the north west: lit when positive
		int32_t zone = 0;          // cISC4ZoneManager::ZoneType
		bool network = false;      // road, rail...
	};

	// Red, green, blue, alpha in this order in memory.
	uint32_t ColourOf(const Cell& cell);

	struct Point
	{
		float x = 0.0f;
		float y = 0.0f;
	};

	// The map turns with the view. `turn` counts quarter turns, as the camera does (0 to 3). Both points go from 0 to 1.
	Point CityToMap(Point city, uint32_t turn);
	Point MapToCity(Point map, uint32_t turn);

	// The data view over the picture of the city, as the game mixes them (0x007A6936): the colours of `data` already have their
	// alpha in them. The result is as large as `data`.
	std::vector<uint32_t> Mix(const std::vector<uint32_t>& city, uint32_t width, uint32_t height, const std::vector<uint32_t>& data, uint32_t dataWidth, uint32_t dataHeight);

	// The picture of the city, filled a part at a time: a large city has 65536 cells.
	class Picture
	{
	public:
		void Reset(uint32_t width, uint32_t height);
		uint32_t Width() const { return width_; }
		uint32_t Height() const { return height_; }
		const std::vector<uint32_t>& Pixels() const { return pixels_; }

		// Calls read(x, z) for the next `count` cells. True when the last cell was read: the picture is complete.
		template <typename Read>
		bool Advance(uint32_t count, Read read)
		{
			const uint32_t cells = width_ * height_;
			if (cells == 0) return false;
			for (; count > 0 && next_ < cells; --count, ++next_) pixels_[next_] = ColourOf(read(next_ % width_, next_ / width_));
			if (next_ < cells) return false;
			next_ = 0;
			return true;
		}

	private:
		uint32_t width_ = 0;
		uint32_t height_ = 0;
		uint32_t next_ = 0;
		std::vector<uint32_t> pixels_;
	};
}
