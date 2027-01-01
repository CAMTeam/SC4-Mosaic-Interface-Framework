// The icons of the buildings: images of the game, read when they are first needed.
#pragma once
#include "catalogue/CataloguePanel.h"
#include "core/BufferPixels.h"

#include <cstdint>
#include <map>
#include <memory>
#include <vector>

class cIGZImGuiService;
class ImGuiTexture;

namespace Catalogue
{
	class IconTextures
	{
	public:
		explicit IconTextures(cIGZImGuiService& service);
		~IconTextures();

		// Call while drawing. Without a picture yet, it is read by the next LoadWanted.
		ImTextureID Get(uint32_t icon);
		// Reads some of the images that were asked for. Call outside of drawing.
		void LoadWanted();
		// Call while ImGui still exists.
		void Clear();

	private:
		struct Entry
		{
			Pixels pixels;                           // only until the texture is made
			bool loaded = false;
			bool used = false;                       // since the last LoadWanted
			std::unique_ptr<ImGuiTexture> texture;
			uint32_t generation = 0;                 // of the graphics device, when the texture was made
		};

		void RemoveUnused();

		cIGZImGuiService& service_;
		std::map<uint32_t, Entry> entries_;
		std::vector<uint32_t> wanted_;
	};
}
