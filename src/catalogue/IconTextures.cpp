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
	constexpr std::size_t kMostIcons = 256;
	constexpr uint32_t kFrames = 4;
	constexpr uint32_t kLargest = 1024;
	constexpr uint32_t kNothing = 0x00FF00FF;      // magenta, transparent

	// Most icons are strips of four frames: disabled, normal, pressed, highlighted. Only the normal one is read. The pixels
	// are red, green, blue and alpha. Magenta is the game's colour for "nothing".
	bool ReadPixels(cIGZBuffer& image, std::vector<uint32_t>& pixels, uint32_t& width, uint32_t& height)
	{
		width = static_cast<uint32_t>(std::max(image.Width(), 0));
		height = static_cast<uint32_t>(std::max(image.Height(), 0));
		if (width == 0 || height == 0 || width > kLargest || height > kLargest || !image.Lock(kReadLock)) return false;
		uint32_t left = 0;
		if (width >= height * (kFrames - 1)) left = width /= kFrames;
		pixels.clear();
		pixels.reserve(static_cast<std::size_t>(width) * height);
		uint32_t highestAlpha = 0;
		for (uint32_t y = 0; y < height; ++y)
			for (uint32_t x = 0; x < width; ++x)
			{
				uint8_t red = 0, green = 0, blue = 0, alpha = 0;
				image.ConvertNativeValueToRGBA(image.GetPixel(left + x, y), red, green, blue, alpha);
				if (red >= 248 && green < 8 && blue >= 248) { pixels.push_back(kNothing); continue; }   // 16-bit images round the colours
				highestAlpha = std::max<uint32_t>(highestAlpha, alpha);
				pixels.push_back(red | green << 8 | blue << 16 | static_cast<uint32_t>(alpha) << 24);
			}
		image.Unlock(kReadLock);
		// Some formats have no alpha, and those with one bit of it give 0x84 for opaque (0x008260C0).
		if (highestAlpha < 255)
			for (uint32_t& pixel : pixels)
				if (pixel != kNothing && (highestAlpha == 0 || pixel >> 24 != 0)) pixel |= 0xFF000000u;
		return true;
	}
}

Catalogue::IconTextures::IconTextures(cIGZImGuiService& service) : service_(service) {}
Catalogue::IconTextures::~IconTextures() = default;

ImTextureID Catalogue::IconTextures::Get(uint32_t icon)
{
	Entry& entry = entries_[icon];
	entry.used = true;
	if (entry.texture && entry.generation != service_.GetDeviceGeneration())   // the graphics device lost it
	{
		entry.texture.reset();
		entry.loaded = false;
	}
	if (!entry.loaded)
	{
		if (std::find(wanted_.begin(), wanted_.end(), icon) == wanted_.end()) wanted_.push_back(icon);
		return {};
	}
	if (!entry.texture)
	{
		if (entry.pixels.empty()) return {};   // the plugin has no such image
		auto texture = std::make_unique<ImGuiTexture>();
		if (!texture->Create(&service_, entry.width, entry.height, entry.pixels.data())) return {};
		entry.texture = std::move(texture);
		entry.generation = service_.GetDeviceGeneration();
		entry.pixels = {};
	}
	return (ImTextureID)(intptr_t)entry.texture->GetID();
}

// The game is a 32-bit program: with thousands of plugins not every icon can stay in memory.
void Catalogue::IconTextures::RemoveUnused()
{
	if (entries_.size() > kMostIcons)
	{
		std::erase_if(entries_, [](const auto& entry) { return !entry.second.used; });
		std::erase_if(wanted_, [this](uint32_t icon) { return !entries_.contains(icon); });
	}
	for (auto& [icon, entry] : entries_) entry.used = false;
}

void Catalogue::IconTextures::LoadWanted()
{
	RemoveUnused();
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
