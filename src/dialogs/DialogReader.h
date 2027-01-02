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
	// The dialogs that wait for the player, from back to front. Only the last one can be used.
	std::vector<cRZAutoRefCount<cIGZWin>> OpenDialogs(cIGZWinMgr& manager);
	// The other windows that are open inside `parent`, from back to front. Groups that only hold windows are left out.
	std::vector<cRZAutoRefCount<cIGZWin>> OpenWindows(cIGZWin& parent);
	// Where the window begins on the screen.
	void Corner(const cIGZWin& window, int32_t& left, int32_t& top);
	uint64_t IdOf(const cIGZWin& window);
	// Lets go of the pictures that were kept. Call when no window is shown any more.
	void ForgetPictures();
	// The part of a window that is not invisible, on the screen.
	Area SeenPart(cIGZWin& window);

	// Nothing when the window has no size, or a control that cannot be shown: the original is seen then.
	std::optional<Dialog> Read(cIGZWin& window);
	// The player moved the window, which is somewhere inside `parent`.
	void MoveWithGroup(cIGZWin& window, const cIGZWin& parent, int32_t x, int32_t y);
	// The control may be gone: then nothing happens.
	void Do(cIGZWinMgr& manager, cIGZWin& window, const Action& action);

	// The image of a picture, a button or a canvas, and the part of it to show. Null when it has none.
	cRZAutoRefCount<cIGZBuffer> ImageOf(cIGZWin& window, const Control& control, Area& part);
}
