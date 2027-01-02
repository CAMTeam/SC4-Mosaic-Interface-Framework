// The original interface of the city view: hides it, brings it back and uses its functions.
//
// It is hidden, not removed. Its buttons are still there, so the game's own menus open beside them as before.
#pragma once
#include "city/Tools.h"

#include <cstdint>
#include <optional>
#include <vector>

class cIGZBuffer;
class cIGZWin;
class cIGZWinMgr;
class cISC4View3DWin;

namespace City
{
	// What the bars take at the edges of the screen, in pixels.
	struct BarSpace
	{
		int32_t top = 0, bottom = 0;
		bool isToolbarAtTop = false;   // the headlines are at the other edge
		int32_t screenHeight = 0;
		bool operator==(const BarSpace&) const = default;
	};

	// Never call these while the screen is drawn: they change windows, and a command can open a dialog.
	class GameInterface
	{
	public:
		// Finds the windows of the open city. False when they are not there.
		bool Open();
		void Close();

		// True while a dialog waits for the player: the original buttons do not work then either.
		bool IsDialogOpen() const;
		// Null when no city is open.
		cIGZWinMgr* Windows() const;
		// The window of the city, with all others in it. Null when no city is open.
		cIGZWin* Window() const { return window_; }
		void ShowOriginal();
		// Hides the original toolbars again if the game has shown them, and moves its other windows, such as the advisors, out
		// of the space of the bars.
		// `hasNews`: false as god in a new city, where the original has none.
		void KeepHidden(const BarSpace& space, bool hasNews);

		void Run(const Action& action);
		// Closes the window of the dashboard that is open, if any.
		void CloseOpenPanel();
		// The button of the original budget that a link of an advisor presses, if there was one. Its window stays closed.
		std::optional<uint32_t> TakeBudgetLink();
		// The mode with the toolbar of the sims that the player has moved in.
		void ToggleMySims();
		// Shows a data view on the city, without the window of the original. 0: none.
		void ShowDataView(uint32_t mode);
		// The one that the player or the game chose. 0: none.
		uint32_t ShownDataView() const;
		// The colours of the shown data view for the whole city, as the original has them on its map. Null when there are none.
		cIGZBuffer* DataViewPicture() const;
		// The window of the original, which has a map of the whole city, the kinds of crime, and morning and evening traffic.
		void ShowDataViewMap(bool show);
		bool IsDataViewMapShown() const;
		// The cheat that makes every reward available.
		bool IsEverythingUnlocked() const;
		// Null when no city is open.
		cISC4View3DWin* View() const { return view_; }

	private:
		// A window of the game that was moved up, or down when `distance` is below zero, to put it back later.
		struct Lifted
		{
			const cIGZWin* window;   // only compared: the window may be gone
			uint32_t id;
			int32_t distance;
			int32_t top;             // where it was left
		};

		static bool MoveOutOfBars(cIGZWin* view, uint32_t id, void* child, void* context);
		void PutBack();
		void HideEverything();
		bool IsOnScreen(uint32_t id) const;
		bool IsPanelOpen() const;
		bool IsInMySims() const;
		void HideHeadlines();
		void MoveHeadlines();
		cIGZWin* DataViewWindow() const;
		void ClosePanels();
		void Click(uint32_t button);
		void ClickWithoutMenu(uint32_t button);
		void PlaceLot(uint32_t lot);
		void UseMenuItem(uint32_t kind, uint32_t id);
		void ToggleNews();

		// Not counted references: the game keeps the view until the city closes, and Close() is called before that. A counted
		// one would be released too late when the game quits after an error.
		cISC4View3DWin* view_ = nullptr;
		cIGZWin* window_ = nullptr;   // the window of view_
		std::vector<Lifted> lifted_;
		BarSpace space_;
		bool wantsDataViewMap_ = false;
		uint32_t openPanel_ = 0;      // the button of the last panel opened
	};
}
