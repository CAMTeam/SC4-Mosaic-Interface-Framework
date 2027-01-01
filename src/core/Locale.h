// The player's Windows settings for numbers and dates, and the texts of the locale files.
#pragma once
#include "population/PopulationModel.h"

#include <cstdint>
#include <string>

namespace Locale
{
	Population::NumberStyle WindowsNumberStyle();
	// A short date in the player's format, in UTF-8.
	std::string FormatDate(uint32_t year, uint32_t month, uint32_t day);
	// Replaces `text` with the LTEXT in the language of the game, if there is one.
	void LoadText(uint32_t instance, std::string& text);
	constexpr uint32_t kInterfaceTexts = 0x6A231EAA;   // the LTEXT group of most texts of the original interface
	// A text of the game or of a plugin, on one line, or empty.
	std::string GameText(uint32_t instance, uint32_t group = kInterfaceTexts);
}
