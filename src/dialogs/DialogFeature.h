// The windows of the game in the style of MOSAIC: query windows, questions, options and lists, and those that stay open beside
// the city, such as the advisors.
#pragma once
#include "dialogs/DialogPanel.h"
#include "dialogs/DialogPictures.h"
#include "cRZAutoRefCount.h"

#include <map>
#include <optional>

class cIGZWin;
class cIGZWinMgr;

namespace Dialogs
{
	class Feature
	{
	public:
		explicit Feature(cIGZImGuiService& service) : service_(service) {}

		// Call while drawing, after the other windows.
		// `bottom`: the windows beside the city end above it.
		void RenderWindows(float scale, float bottom);
		void RenderDialog(float scale);
		// Passes on what the player did and reads the windows again: the dialog that waits, and the others inside `parent`.
		// Call outside of drawing, also while a dialog is open.
		void Work(cIGZWinMgr& manager, cIGZWin& parent);
		// True while a dialog waits for the player.
		bool IsDialogShown() const;
		// Nothing is shown any more. Call outside of drawing or while nothing of it was drawn in this frame.
		void Forget();
		// Releases the textures. Call while ImGui still exists.
		void Clear() { Forget(); }

	private:
		// One window of the game and what MOSAIC draws over it.
		struct Mirror
		{
			explicit Mirror(cIGZImGuiService& service) : pictures(service) {}
			Panel panel;
			Pictures pictures;
			Dialog dialog;
			int32_t left = 0, top = 0;   // of the original at the last look
		};

		void RenderMirror(Mirror& mirror, float scale, float bottom, bool isBehind);

		cIGZImGuiService& service_;
		std::map<uint64_t, Mirror> mirrors_;
		std::vector<uint64_t> order_;   // from back to front
		std::vector<Action> actions_;
		uint64_t nextRead_ = 0;
		uint64_t nextPaint_ = 0;
	};
}
