// The dialogs of the game in the style of MOSAIC: query windows, questions, options and lists.
#pragma once
#include "dialogs/DialogPanel.h"
#include "dialogs/DialogPictures.h"

#include <map>
#include <optional>

class cIGZWinMgr;

namespace Dialogs
{
	class Feature
	{
	public:
		explicit Feature(cIGZImGuiService& service) : service_(service) {}

		// Call while drawing, after the other windows.
		void Render(float scale);
		// Passes on what the player did and reads the dialog again. Call outside of drawing, also while a dialog is open.
		void Work(cIGZWinMgr& manager);
		// Also when it is shown as the original.
		bool IsShown() const { return !order_.empty(); }
		// The dialog is not shown any more. Call outside of drawing or while nothing of it was drawn in this frame.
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
		};

		cIGZImGuiService& service_;
		std::map<uint64_t, Mirror> mirrors_;
		std::vector<uint64_t> order_;   // the dialogs that are open, from back to front
		std::vector<Action> actions_;
		uint64_t nextRead_ = 0;
	};
}
