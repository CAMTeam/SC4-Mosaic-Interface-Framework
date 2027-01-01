#include "catalogue/IconTextures.h"
#include "core/BufferPixels.h"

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
	constexpr std::size_t kImagesAtOnce = 8;
	constexpr std::size_t kMostIcons = 256;
	constexpr int32_t kFrames = 4;

	// Most icons are strips of four frames: disabled, normal, pressed, highlighted. Only the normal one is read.
	bool ReadIcon(cIGZBuffer& image, Pixels& pixels)
	{
		const int32_t width = image.Width(), height = image.Height();
		const bool isStrip = width >= height * (kFrames - 1);
		const int32_t frame = isStrip ? width / kFrames : width;
		return ReadPixels(image, isStrip ? frame : 0, 0, frame, height, pixels);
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
		if (entry.pixels.colours.empty()) return {};   // the plugin has no such image
		auto texture = std::make_unique<ImGuiTexture>();
		if (!texture->Create(&service_, entry.pixels.width, entry.pixels.height, entry.pixels.colours.data())) return {};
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
		if (!ReadIcon(*image, entry.pixels)) entry.pixels = {};
		image->Release();
	}
}

void Catalogue::IconTextures::Clear()
{
	entries_.clear();
	wanted_.clear();
}
