// The dialogs of the game in the style of MOSAIC: query windows, questions and options.
#pragma once
#include "dialogs/DialogPanel.h"
#include "dialogs/DialogPictures.h"

#include <optional>

namespace Dialogs
{
	class Feature
	{
	public:
		explicit Feature(cIGZImGuiService& service) : pictures_(service) {}

		// Call while drawing, after the other windows.
		void Render(float scale);
		// Passes on what the player did and reads the dialog again. Call outside of drawing, also while a dialog is open.
		void Work(cIGZWinMgr& manager);
		bool IsShown() const { return dialog_.has_value(); }
		// The dialog is not shown any more. Its textures stay until Clear or the next dialog.
		void Forget();
		// Releases the textures. Call while ImGui still exists.
		void Clear() { pictures_.Clear(); }

	private:
		Panel panel_;
		Pictures pictures_;
		std::optional<Dialog> dialog_;
		std::vector<Action> actions_;
		uint64_t nextRead_ = 0;
		int32_t open_ = 0;   // dialogs, at the last read
	};
}
