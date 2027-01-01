// Reads the departments of the budget and their lines from the game, and sets the funding of single buildings.
#pragma once
#include "budget/BudgetModel.h"

class cISC4BudgetSimulator;
class cISC4City;

namespace Budget
{
	// `departmentWithBuildings`: the only one whose buildings are read. 0: none.
	void ReadDepartments(cISC4City& city, cISC4BudgetSimulator& simulator, uint32_t departmentWithBuildings, Data& data);

	void ApplyBuildingFunding(cISC4City& city, const Change& change);
}
