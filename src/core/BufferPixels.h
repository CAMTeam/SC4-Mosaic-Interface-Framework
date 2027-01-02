// Reads the pixels of an image of the game.
#pragma once
#include "core/Pixels.h"

class cIGZBuffer;

constexpr int32_t kLargestPicture = 1024;   // width and height

struct Pixels
{
	std::vector<uint32_t> colours;   // red, green, blue and alpha
	uint32_t width = 0;
	uint32_t height = 0;
};

// The part of `image` that begins at `left`, `top`. What the game does not draw, such as magenta, becomes transparent. False
// when the part is empty, too large or outside of the image, or when its colours cannot be read.
bool ReadPixels(cIGZBuffer& image, int32_t left, int32_t top, int32_t width, int32_t height, Pixels& pixels);

// All of `image` as it is, with the alpha that is in it.
bool ReadRawPixels(cIGZBuffer& image, Pixels& pixels);

// Where something of this part of `image` can be seen. All of it when that cannot be found out.
std::optional<PixelArea> SeenOf(cIGZBuffer& image, const PixelArea& part);
