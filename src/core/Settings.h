// SC4Mosaic.ini, next to the DLL. The defaults here are the ones written in the file.
#pragma once
#include <string>

struct Settings
{
	bool cityInterfaceEnabled = true;
	bool regionInterfaceEnabled = true;
	bool populationPanelEnabled = true;
	bool populationPanelStartsOpen = true;
	// 0 = chosen from the height of the game window.
	float scale = 0.0f;

	// The theme, as themes/ThemeList.h writes it. The player chooses it in the game.
	std::string theme;

	// Where the bars are, as Theme::Written writes it. Also chosen in the game.
	std::string bars;

	static Settings Load();
	// False when the file cannot be written.
	static bool SaveTheme(const std::string& theme);
	static bool SaveBars(const std::string& bars);
};
