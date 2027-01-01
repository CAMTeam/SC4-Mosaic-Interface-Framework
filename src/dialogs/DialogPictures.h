// The pictures of a dialog of the game, as textures.
#pragma once
#include "core/BufferPixels.h"
#include "dialogs/DialogPanel.h"

#include <map>
#include <memory>

class cIGZImGuiService;
class cIGZWinMgr;
class ImGuiTexture;

namespace Dialogs
{
	class Pictures
	{
	public:
		explicit Pictures(cIGZImGuiService& service);
		~Pictures();

		// Reads the pictures again. Call outside of drawing.
		void Read(cIGZWinMgr& manager, const Dialog& dialog);
		// Call while drawing.
		ImTextureID Get(uint64_t control);
		// Call while ImGui still exists.
		void Clear();

	private:
		struct Entry
		{
			Pixels pixels;
			bool hasChanged = true;      // since the texture was made
			std::unique_ptr<ImGuiTexture> texture;
			uint32_t generation = 0;     // of the graphics device, when the texture was made
		};

		cIGZImGuiService& service_;
		std::map<uint64_t, Entry> entries_;
	};
}
