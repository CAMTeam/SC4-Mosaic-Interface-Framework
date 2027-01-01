// Reads the budget of a city and applies what the player changes.
#pragma once
#include "budget/BudgetModel.h"

class cISC4City;

namespace Budget
{
	// False when the game has no budget now.
	bool Read(cISC4City& city, Data& data);
	// Does everything but Change::Kind::Details.
	void Apply(cISC4City& city, const Change& change);
}
