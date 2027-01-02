// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * Budget simulator, vtable 0x00AB0908; departments 0x00AB0EB0. The slots and arguments of gzcom-dll were compared with them.
//  * The original window sets a tax with SetTaxRate (0x0068FD70), the funding of a department with SetFundingPercentage(value, 0)
//    (0x006AC1B0), an ordinance with SetOrdinanceOn (slot 0x34) and a loan with IssueBond (0x006916F0, which checks the limits).
//  * The year: GetEstIncome (0x00690270) and GetEstExpenses (0x006902D0) add what was paid since January and this month times the
//    months that are left. The original has such amounts too, twelve times the month for single lines (0x007672B3), but its
//    switch for them is in a part that is never shown (UI script 0xAA3ACDFE, buttons 0x4A8879CC to 0x4A8879DD).
//  * The term of a new loan is the same for all: GetLoanTimeInMonths (0x00694250), as in 0x0076616D.
//  * The departments: see DepartmentReader.cpp.
// Confidence: probable. Not yet tested in game.

#include "budget/BudgetReader.h"
#include "budget/DepartmentReader.h"
#include "catalogue/CatalogueModel.h"

#include "cIGZString.h"
#include "cISC4BudgetSimulator.h"
#include "cISC4City.h"
#include "cISC4DepartmentBudget.h"
#include "cISC4Ordinance.h"
#include "cISC4OrdinanceSimulator.h"
#include "SC4Percentage.h"
#include "SC4Vector.h"

#include <algorithm>

namespace
{
	using namespace Budget;

	std::string TextOf(const cIGZString& text) { return Catalogue::ToUtf8({ text.ToChar(), text.Strlen() }); }

	void ReadLoans(cISC4BudgetSimulator& simulator, int64_t loanOfPlayer, Data& data)
	{
		data.loans.clear();
		SC4Vector<cISC4BudgetSimulator::LoanInfo> loans;
		simulator.GetAllLoans(loans);
		for (const cISC4BudgetSimulator::LoanInfo& loan : loans)
			data.loans.push_back({ loan.totalLoanAmount, loan.monthlyPayment, loan.yearsRemaining * 12 + loan.monthsRemaining });
		data.borrowed = simulator.GetTotalBorrowed();
		data.borrowingLimit = simulator.GetCurrentBorrowingLimit();
		data.loanStep = simulator.GetBondIncrement();
		data.highestLoan = simulator.GetCurrentBondLimit();
		data.mostLoans = static_cast<std::size_t>(std::max<int64_t>(simulator.GetCurrentMaxOutstandingBondsLimit(), 0));
		data.offer = { loanOfPlayer, 0, 0, 0 };
		if (loanOfPlayer > 0) data.offer = { loanOfPlayer, simulator.GetMonthlyPaymentForLoan(loanOfPlayer), simulator.GetFullCostOfLoan(loanOfPlayer), simulator.GetLoanTimeInMonths() };
	}

	void ReadOrdinances(cISC4OrdinanceSimulator& simulator, std::vector<Ordinance>& ordinances)
	{
		ordinances.clear();
		uint32_t count = simulator.GetOrdinanceAvailableCount();
		std::vector<uint32_t> ids(count);
		if (count > 0) simulator.GetOrdinanceAvailableArray(ids.data(), count);
		ids.resize(std::min<std::size_t>(count, ids.size()));
		for (const uint32_t id : ids)
		{
			cISC4Ordinance* const ordinance = simulator.GetOrdinanceByID(id);
			if (!ordinance) continue;
			const cIGZString* const name = ordinance->GetName();
			const cIGZString* const description = ordinance->GetDescription();
			ordinances.push_back({ id, name ? TextOf(*name) : std::string(), description ? TextOf(*description) : std::string(),
				ordinance->GetCurrentMonthlyIncome(), ordinance->IsOn() ? ordinance->GetRetracmentIncome() : ordinance->GetEnactmentIncome(),
				ordinance->IsOn(), ordinance->IsIncomeOrdinance() });
		}
		std::sort(ordinances.begin(), ordinances.end(), [](const Ordinance& a, const Ordinance& b) { return a.name < b.name; });
	}
}

bool Budget::Read(cISC4City& city, int64_t loan, uint32_t departmentWithBuildings, Data& data)
{
	cISC4BudgetSimulator* const simulator = city.GetBudgetSimulator();
	cISC4OrdinanceSimulator* const ordinances = city.GetOrdinanceSimulator();
	if (!simulator || !ordinances) return false;
	data.funds = simulator->GetTotalFunds();
	data.income = simulator->GetTotalMonthlyIncome();
	data.expenses = simulator->GetTotalMonthlyExpense();
	data.year = { simulator->GetEstIncome(), simulator->GetEstExpenses(), simulator->GetYTDIncome(), simulator->GetYTDExpenses() };
	for (std::size_t n = 0; n < kTaxes; ++n)
		data.taxes[n] = { simulator->GetTaxRate(static_cast<uint32_t>(n)), simulator->GetTaxIncome(static_cast<int32_t>(n)) };
	ReadDepartments(city, *simulator, departmentWithBuildings, data);
	ReadOrdinances(*ordinances, data.ordinances);
	ReadLoans(*simulator, loan, data);
	return true;
}

void Budget::Apply(cISC4City& city, const Change& change)
{
	cISC4BudgetSimulator* const simulator = city.GetBudgetSimulator();
	cISC4OrdinanceSimulator* const ordinances = city.GetOrdinanceSimulator();
	if (!simulator || !ordinances) return;
	switch (change.kind)
	{
	case Change::Kind::Tax:
		simulator->SetTaxRate(change.id, std::clamp(change.value, 0.0f, kHighestTax));
		break;
	case Change::Kind::Funding:
		if (cISC4DepartmentBudget* const budget = simulator->GetDepartmentBudget(change.id))
			budget->SetFundingPercentage(SC4Percentage{ change.value / 100.0f }, 0);
		break;
	case Change::Kind::BuildingFunding:
		ApplyBuildingFunding(city, change);
		break;
	case Change::Kind::Ordinances:
		// One can become unavailable after the player ticked it. The game does not check that.
		for (const auto& [id, isOn] : change.ordinances) if (ordinances->IsOrdinanceAvailable(id)) ordinances->SetOrdinanceOn(id, isOn);
		break;
	case Change::Kind::Loan:
		simulator->IssueBond(static_cast<uint32_t>(change.amount));
		break;
	case Change::Kind::None:
	case Change::Kind::Deal:      // see DealReader.cpp
		break;
	}
}
