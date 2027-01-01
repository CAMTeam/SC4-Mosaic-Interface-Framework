// Finds the dialog of the game that waits for the player, reads its controls and passes on what the player does.
//
// The original dialog stays where it is, below the window of MOSAIC, and does all the work. So the query windows of
// plugins are drawn too, and nothing of the game's own code is repeated here.
#pragma once
#include "dialogs/DialogModel.h"

#include "cRZAutoRefCount.h"

#include <optional>

class cIGZBuffer;
class cIGZWin;
class cIGZWinMgr;

namespace Dialogs
{
	// Nothing when no dialog is open, or when it has a control that MOSAIC cannot draw: the original is seen then.
	// Never call this while the screen is drawn.
	std::optional<Dialog> Read(cIGZWinMgr& manager);

	// The dialog and the control may be gone: then nothing happens.
	void Do(cIGZWinMgr& manager, const Action& action);

	// The image of a picture or a button, and the part of it to show. Null when it has none.
	cRZAutoRefCount<cIGZBuffer> ImageOf(cIGZWinMgr& manager, uint64_t dialog, const Control& control, Area& part);
}
