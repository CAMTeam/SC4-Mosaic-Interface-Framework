// The windows of the game in the style of MOSAIC: query windows, questions, options and lists, and those that stay open beside
// the city, such as the advisors.
#pragma once
#include "core/Pace.h"
#include "dialogs/DialogPanel.h"
#include "dialogs/DialogPictures.h"

#include "cRZAutoRefCount.h"

#include <map>
#include <optional>
#include <set>
#include <span>

class cIGZWin;
class cIGZWinMgr;

namespace Dialogs
{
	class Feature
	{
	public:
		Feature(cIGZImGuiService& service, const IconSet& icons);

		// Call while drawing: the windows before the other ones of MOSAIC, the dialogs after them.
		// The windows beside the city stay between `top` and `bottom`.
		void RenderWindows(float scale, float top, float bottom);
		void RenderDialogs(float scale);
		// Passes on what the player did and reads the windows again: the dialogs that wait, and the others inside `parent`.
		// Call outside of drawing, also while a dialog is open.
		// `without`: the IDs of windows that are left out.
		void Work(cIGZWinMgr& manager, cIGZWin& parent, std::span<const uint32_t> without = {});
		// True while a dialog waits for the player, also when it is shown as the original.
		bool IsDialogOpen() const { return !dialogs_.empty(); }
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
		using Originals = std::vector<cRZAutoRefCount<cIGZWin>>;

		bool IsOriginalInFront() const;
		void RenderMirror(uint64_t id, float scale, float top, float bottom, bool isBehind);
		void PassOn(cIGZWinMgr& manager, const cIGZWin& parent, const Originals& originals);
		void Follow(const Originals& originals);
		void ReadAll(const Originals& originals);
		void Stack();

		cIGZImGuiService& service_;
		const IconSet& icons_;
		std::map<uint64_t, Mirror> mirrors_;   // without the windows that MOSAIC cannot draw
		std::vector<uint64_t> windows_, dialogs_;   // that are open, from back to front
		std::vector<uint64_t> stack_;          // the windows as ImGui has them
		std::set<uint64_t> named_;             // every window that ImGui has seen in this stack
		uint32_t stackNumber_;
		std::vector<Action> actions_;
		std::optional<Action> held_;           // the canvas that the mouse holds
		static constexpr uint64_t kReadMilliseconds = 250;
		Pace reading_{ kReadMilliseconds };
		uint64_t nextPaint_ = 0;
	};
}
