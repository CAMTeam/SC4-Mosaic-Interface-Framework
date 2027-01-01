#include "core/BufferPixels.h"

#include "cIGZBuffer.h"

#include <algorithm>

namespace
{
	constexpr uint32_t kReadLock = 0x40;           // the flag with which the game reads pixels
	constexpr int32_t kLargest = 1024;
	constexpr uint32_t kNothing = 0x00FF00FF;      // magenta, transparent
}

bool ReadPixels(cIGZBuffer& image, int32_t left, int32_t top, int32_t width, int32_t height, Pixels& pixels)
{
	if (left < 0 || top < 0 || width <= 0 || height <= 0 || width > kLargest || height > kLargest ||
		left > image.Width() - width || top > image.Height() - height || !image.Lock(kReadLock)) return false;
	pixels.width = static_cast<uint32_t>(width);
	pixels.height = static_cast<uint32_t>(height);
	std::vector<uint32_t>& colours = pixels.colours;
	colours.clear();
	colours.reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
	uint32_t highestAlpha = 0;
	for (int32_t y = top; y < top + height; ++y)
		for (int32_t x = left; x < left + width; ++x)
		{
			uint8_t red = 0, green = 0, blue = 0, alpha = 0;
			image.ConvertNativeValueToRGBA(image.GetPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y)), red, green, blue, alpha);
			if (red >= 248 && green < 8 && blue >= 248) { colours.push_back(kNothing); continue; }   // 16-bit images round the colours
			highestAlpha = std::max<uint32_t>(highestAlpha, alpha);
			colours.push_back(red | green << 8 | blue << 16 | static_cast<uint32_t>(alpha) << 24);
		}
	image.Unlock(kReadLock);
	// Some formats have no alpha, and those with one bit of it give 0x84 for opaque (0x008260C0).
	if (highestAlpha < 255)
		for (uint32_t& colour : colours)
			if (colour != kNothing && (highestAlpha == 0 || colour >> 24 != 0)) colour |= 0xFF000000u;
	return true;
}
