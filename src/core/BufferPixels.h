// Reads the pixels of an image of the game.
#pragma once
#include <cstdint>
#include <vector>

class cIGZBuffer;

constexpr int32_t kLargestPicture = 1024;   // width and height

struct Pixels
{
	std::vector<uint32_t> colours;   // red, green, blue and alpha
	uint32_t width = 0;
	uint32_t height = 0;
};

// The part of `image` that begins at `left`, `top`. Magenta, the game's colour for "nothing", becomes transparent. False when
// the part is empty, too large or outside of the image.
bool ReadPixels(cIGZBuffer& image, int32_t left, int32_t top, int32_t width, int32_t height, Pixels& pixels);
