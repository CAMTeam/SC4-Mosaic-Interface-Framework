#include "catalogue/IconTextures.h"

#include "cGZPersistResourceKey.h"
#include "cIGZBuffer.h"
#include "cIGZPersistBufferResource.h"
#include "cIGZPersistResourceManager.h"
#include "cRZAutoRefCount.h"
#include "GZServPtrs.h"
#include "cIGZImGuiService.h"
#include "ImGuiTexture.h"

#include <algorithm>

namespace
{
	constexpr uint32_t kImageType = 0x856DDBAC;
	constexpr uint32_t kIconGroup = 0x6A386D26;    // 0x007F0388
	constexpr uint32_t kReadLock = 0x40;           // the flag with which the game reads pixels
	constexpr std::size_t kImagesAtOnce = 8;
	constexpr uint32_t kFrames = 4;                // disabled, normal, pressed, highlighted

	// The pixels as red, green, blue, alpha. Magenta is the game's colour for "nothing".
	bool ReadPixels(cIGZBuffer& image, std::vector<uint32_t>& pixels, uint32_t& width, uint32_t& height)
	{
		width = static_cast<uint32_t>(std::max(image.Width(), 0));
		height = static_cast<uint32_t>(std::max(image.Height(), 0));
		if (width == 0 || height == 0 || width > 1024 || height > 1024 || !image.Lock(kReadLock)) return false;
		pixels.resize(static_cast<std::size_t>(width) * height);
		for (uint32_t y = 0; y < height; ++y)
			for (uint32_t x = 0; x < width; ++x)
			{
				uint8_t red = 0, green = 0, blue = 0, alpha = 255;
				image.ConvertNativeValueToRGB(image.GetPixel(x, y), red, green, blue);
				if (red >= 248 && green < 8 && blue >= 248) alpha = 0;   // 16-bit images round the colours
				pixels[static_cast<std::size_t>(y) * width + x] = red | green << 8 | blue << 16 | static_cast<uint32_t>(alpha) << 24;
			}
		image.Unlock(kReadLock);
		return true;
	}
}

Catalogue::IconTextures::IconTextures(cIGZImGuiService& service) : service_(service) {}
Catalogue::IconTextures::~IconTextures() = default;

Catalogue::Panel::Picture Catalogue::IconTextures::Get(uint32_t icon)
{
	Entry& entry = entries_[icon];
	if (!entry.loaded)
	{
		if (std::find(wanted_.begin(), wanted_.end(), icon) == wanted_.end()) wanted_.push_back(icon);
		return {};
	}
	if (entry.pixels.empty()) return {};   // the plugin has no such image
	// The pixels are kept: the graphics device can lose its textures.
	if (!entry.texture) entry.texture = std::make_unique<ImGuiTexture>();
	void* id = entry.texture->GetID();
	if (!id && entry.texture->Create(&service_, entry.width, entry.height, entry.pixels.data())) id = entry.texture->GetID();
	if (!id) return {};
	Panel::Picture picture;
	picture.id = (ImTextureID)(intptr_t)id;
	// Most icons are strips of four frames. The second one is the normal state.
	if (entry.width >= entry.height * (kFrames - 1))
	{
		picture.from = ImVec2(1.0f / kFrames, 0.0f);
		picture.to = ImVec2(2.0f / kFrames, 1.0f);
	}
	return picture;
}

void Catalogue::IconTextures::LoadWanted()
{
	const cIGZPersistResourceManagerPtr resources;
	for (std::size_t n = 0; n < kImagesAtOnce && !wanted_.empty(); ++n)
	{
		const uint32_t icon = wanted_.back();
		wanted_.pop_back();
		Entry& entry = entries_[icon];
		entry.loaded = true;
		cRZAutoRefCount<cIGZPersistBufferResource> resource;
		const cGZPersistResourceKey key(kImageType, kIconGroup, icon);
		if (!resources || !resources->GetResource(key, GZIID_cIGZPersistBufferResource, resource.AsPPVoid(), 0, nullptr) || !resource) continue;
		// GetBuffer adds a reference (0x006028EC to 0x006028FD).
		cIGZBuffer* const image = resource->GetBuffer();
		if (!image) continue;
		if (!ReadPixels(*image, entry.pixels, entry.width, entry.height)) entry.pixels.clear();
		image->Release();
	}
}

void Catalogue::IconTextures::Clear()
{
	entries_.clear();
	wanted_.clear();
}
