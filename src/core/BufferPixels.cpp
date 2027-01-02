// Sources, SimCity 4.exe 1.1.641 (disasm): the game has two kinds of images.
//  * Those in memory (tables 0x00AC1400 and 0x00ADB418). ConvertNativeValueToRGBA (0x008260A0) knows their formats.
//  * Those of the graphics system (table 0x00AC1550), which a window with a buffer of its own paints into (0x0082B980).
//    ConvertNativeValueToRGBA does nothing there and returns false (0x0041D4C0), only ConvertNativeValueToRGB (0x0082AE10)
//    works. What is transparent has the colour of GetTransparentColor.
// Confidence: probable. Not yet tested in game.

#include "core/BufferPixels.h"

#include "cIGZBuffer.h"

namespace
{
	constexpr uint32_t kReadLock = 0x40;            // the flag with which the game reads pixels
	constexpr uint32_t kColourBits = 0x00FFFFFF;    // with 32 bits for a pixel, the rest may be anything
	constexpr uint32_t kHalfSeen = 128;             // of the alpha

	bool HasAlpha(const cIGZBuffer& image)
	{
		cGZBufferColorType type{};
		image.GetColorType(type);
		return type.bufferType == cGZBufferColorType::A1R5G5B5 || type.bufferType == cGZBufferColorType::A4R4G4B4 || type.bufferType == cGZBufferColorType::A8R8G8B8;
	}

	// An image that is locked while this exists.
	class Reader
	{
	public:
		explicit Reader(cIGZBuffer& image) : image_(image), isOpen_(image.Lock(kReadLock))
		{
			if (!isOpen_) return;
			uint8_t part = 0;
			isDrawn_ = !image.ConvertNativeValueToRGBA(0, part, part, part, part);
			canRead_ = !isDrawn_ || image.ConvertNativeValueToRGB(0, part, part, part);
			hasAlpha_ = !isDrawn_ && ::HasAlpha(image);
			hasKey_ = image.GetTransparentColor(key_);
			if (isDrawn_ && image.GetBitsPerPixel() > 24) mask_ = kColourBits;
		}
		~Reader() { if (isOpen_) image_.Unlock(kReadLock); }
		Reader(const Reader&) = delete;
		Reader& operator=(const Reader&) = delete;

		bool CanRead() const { return isOpen_ && canRead_; }
		bool HasAlpha() const { return hasAlpha_; }

		uint32_t At(int32_t x, int32_t y)
		{
			const uint32_t native = image_.GetPixel(static_cast<uint32_t>(x), static_cast<uint32_t>(y));
			if (hasKey_ && ((native ^ key_) & mask_) == 0) return kNoPixel;
			uint8_t red = 0, green = 0, blue = 0, alpha = 255;
			if (isDrawn_) image_.ConvertNativeValueToRGB(native, red, green, blue);
			else image_.ConvertNativeValueToRGBA(native, red, green, blue, alpha);
			if (red >= 248 && green < 8 && blue >= 248) return kNoPixel;   // 16-bit images round the colours
			if (!hasAlpha_) alpha = 255;
			return red | green << 8 | blue << 16 | static_cast<uint32_t>(alpha) << 24;
		}

	private:
		cIGZBuffer& image_;
		uint32_t key_ = 0;
		uint32_t mask_ = 0xFFFFFFFF;
		bool isOpen_ = false, isDrawn_ = false, canRead_ = false, hasAlpha_ = false, hasKey_ = false;
	};

	bool IsInside(const cIGZBuffer& image, int32_t left, int32_t top, int32_t width, int32_t height)
	{
		return left >= 0 && top >= 0 && width > 0 && height > 0 && left <= image.Width() - width && top <= image.Height() - height;
	}
}

bool ReadPixels(cIGZBuffer& image, int32_t left, int32_t top, int32_t width, int32_t height, Pixels& pixels)
{
	if (!IsInside(image, left, top, width, height) || width > kLargestPicture || height > kLargestPicture) return false;
	Reader reader(image);
	if (!reader.CanRead()) return false;
	pixels.width = static_cast<uint32_t>(width);
	pixels.height = static_cast<uint32_t>(height);
	pixels.colours.clear();
	pixels.colours.reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
	for (int32_t y = top; y < top + height; ++y)
		for (int32_t x = left; x < left + width; ++x) pixels.colours.push_back(reader.At(x, y));
	if (reader.HasAlpha()) CompleteAlpha(pixels.colours);
	return true;
}

std::optional<PixelArea> SeenOf(cIGZBuffer& image, const PixelArea& part)
{
	if (!IsInside(image, part.left, part.top, part.right - part.left, part.bottom - part.top)) return part;
	Reader reader(image);
	if (!reader.CanRead()) return part;
	return FindSeen(part, [&](int32_t x, int32_t y) { return reader.At(x, y) >> 24 >= kHalfSeen; });
}
