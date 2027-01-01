// SC4Mosaic.ini, next to the DLL. The defaults here are the ones written in the file.
#pragma once

struct Settings
{
	bool cityInterfaceEnabled = true;
	bool regionInterfaceEnabled = true;
	bool populationPanelEnabled = true;
	bool populationPanelStartsOpen = true;
	// 0 = chosen from the height of the game window.
	float scale = 0.0f;

	static Settings Load();
};
