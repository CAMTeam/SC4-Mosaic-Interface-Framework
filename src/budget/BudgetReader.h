// Reads the budget of a city and applies what the player changes.
#pragma once
#include "budget/BudgetModel.h"

class cISC4City;

namespace Budget
{
	// False when the game has no budget now.
	// `loan`: the amount that the player is thinking of, for Data::offer.
	bool Read(cISC4City& city, int64_t loan, Data& data);
	// Does everything but Change::Kind::Details.
	void Apply(cISC4City& city, const Change& change);
}
