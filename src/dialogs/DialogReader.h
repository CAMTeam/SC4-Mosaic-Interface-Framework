// Reads the controls of a window of the game and passes on what the player does.
//
// The original window stays where it is, below the one of MOSAIC, and does all the work. So the query windows of plugins are
// drawn too, and nothing of the game's own code is repeated here.
#pragma once
#include "dialogs/DialogModel.h"

#include "cRZAutoRefCount.h"

#include <optional>
#include <vector>

class cIGZBuffer;
class cIGZWin;
class cIGZWinMgr;

// Never call these while the screen is drawn.
namespace Dialogs
{
	// The dialog that waits for the player. Null when there is none.
	cRZAutoRefCount<cIGZWin> OpenDialog(cIGZWinMgr& manager);
	// The other windows that are open inside `parent`, from back to front: each one with a background of its own.
	std::vector<cRZAutoRefCount<cIGZWin>> OpenWindows(cIGZWin& parent);
	uint64_t IdOf(const cIGZWin& window);

	// Where the window begins on the screen.
	void Corner(const cIGZWin& window, int32_t& left, int32_t& top);
	// Nothing when the window has no size.
	std::optional<Dialog> Read(cIGZWin& window);
	// The control may be gone: then nothing happens.
	void Do(cIGZWinMgr& manager, cIGZWin& window, const Action& action);

	// The image of a picture, a button or a canvas, and the part of it to show. Null when it has none.
	cRZAutoRefCount<cIGZBuffer> ImageOf(cIGZWin& window, const Control& control, Area& part);
}
