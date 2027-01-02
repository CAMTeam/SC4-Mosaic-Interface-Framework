// The pictures of a dialog of the game, as textures.
#pragma once
#include "core/BufferPixels.h"
#include "dialogs/DialogPanel.h"

#include "cIGZBuffer.h"
#include "cRZAutoRefCount.h"

#include <map>
#include <memory>

class cIGZImGuiService;
class cIGZWin;
class ImGuiTexture;

namespace Dialogs
{
	class Pictures
	{
	public:
		explicit Pictures(cIGZImGuiService& service);
		~Pictures();

		// Reads the pictures again. Call outside of drawing.
		// `onlyMoving`: only the small canvases, such as the headlines and the instruments of a vehicle.
		void Read(cIGZWin& window, const Dialog& dialog, bool onlyMoving = false);
		// Call while drawing.
		Picture Get(uint64_t control);
		// Call while ImGui still exists.
		void Clear();

	private:
		struct Entry
		{
			Pixels pixels;
			cRZAutoRefCount<cIGZBuffer> background;   // the image that the pixels are from. Kept, so that no other gets its address.
			bool hasChanged = true;      // since the texture was made
			std::unique_ptr<ImGuiTexture> texture;
			uint32_t generation = 0;     // of the graphics device, when the texture was made
		};

		cIGZImGuiService& service_;
		std::map<uint64_t, Entry> entries_;
	};
}
