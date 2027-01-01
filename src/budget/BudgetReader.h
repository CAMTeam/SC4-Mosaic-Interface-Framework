// Reads the budget of a city and applies what the player changes.
#pragma once
#include "budget/BudgetModel.h"

class cISC4City;

namespace Budget
{
	// False when the game has no budget now.
	// `loan`: the amount that the player is thinking of, for Data::offer.
	// `departmentWithBuildings`: the only one whose buildings are read, because that takes longer. 0: none.
	bool Read(cISC4City& city, int64_t loan, uint32_t departmentWithBuildings, Data& data);
	// Does everything but Change::Kind::Deal, see DealReader.h.
	void Apply(cISC4City& city, const Change& change);
}
