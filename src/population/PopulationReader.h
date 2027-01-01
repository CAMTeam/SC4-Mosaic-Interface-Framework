// Reads the numbers of the population panel from the open city.
#pragma once
#include "population/PopulationModel.h"

class cISC4City;

namespace Population
{
	// False when the city is not ready.
	bool ReadCity(cISC4City& city, Data& data);

	// The panel's texts in the language of the game.
	Texts LoadTexts();
}
