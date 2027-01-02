// The taskbar of Windows, which can lie over a game window without borders.
#pragma once

namespace Taskbar
{
	// What it takes at the lower edge of the screen with the game, in pixels. 0 when it is elsewhere or hides by itself.
	// `window`: the one of the game (HWND). Without it the main screen counts.
	float HeightBelow(void* window);
}
