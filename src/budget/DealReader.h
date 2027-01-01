// Reads and changes the deals with the neighbour cities in the game.
#pragma once
#include "budget/BudgetModel.h"

class cISC4City;

namespace Budget
{
	// Replaces `deals`. Without `withProposals` the deals that are only possible stay as they are: the game needs more
	// time to look for them.
	void ReadDeals(cISC4City& city, bool withProposals, std::vector<Deal>& deals);

	// Begins, changes or ends the deal of `change`.
	void ApplyDeal(cISC4City& city, const Change& change);
}
