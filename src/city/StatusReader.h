// Reads the numbers of the status bar from the open city.
#pragma once
#include "city/CityTexts.h"
#include "city/StatusModel.h"

class cISC4City;

namespace City
{
	// False when the city is not ready.
	bool ReadStatus(cISC4City& city, StatusData& data);

	// The texts in the language of the game.
	Texts LoadTexts();
}
