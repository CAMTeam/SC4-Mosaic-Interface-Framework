// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * Budget simulator, vtable 0x00AB0908; departments 0x00AB0EB0. The slots and arguments of gzcom-dll were compared with them.
//  * The original window sets a tax with SetTaxRate (0x0068FD70), the funding of a department with SetFundingPercentage(value, 0)
//    (0x006AC1B0), an ordinance with SetOrdinanceOn (slot 0x34) and a loan with IssueBond (0x006916F0, which checks the limits).
//  * The groups of departments are those of the buttons of the original window, 0x00768D0E to 0x00768E04.
//  * The list of departments of a group (0x00691DA5) has a reference for each one. SC4Vector releases them: do not do it here.
// Confidence: probable. Not yet tested in game.

#include "budget/BudgetReader.h"
#include "catalogue/CatalogueModel.h"

#include "cIGZString.h"
#include "cISC4BudgetSimulator.h"
#include "cISC4City.h"
#include "cISC4DepartmentBudget.h"
#include "cISC4Ordinance.h"
#include "cISC4OrdinanceSimulator.h"
#include "cRZBaseString.h"
#include "SC4Percentage.h"
#include "SC4Vector.h"

#include <algorithm>

namespace
{
	using namespace Budget;

	constexpr uint32_t kDepartmentGroups[] = { 0x0A5A72D1, 0xAA369059, 0x4A357B40, 0x6A357B7F, 0x4A357EAF, 0x6A357B96, 0xEA597195 };

	std::string TextOf(const cIGZString& text) { return Catalogue::ToUtf8({ text.ToChar(), text.Strlen() }); }

	Department ReadDepartment(cISC4DepartmentBudget& budget)
	{
		Department department;
		department.id = budget.GetDepartmentID();
		cRZBaseString name;
		// Its result means nothing: the function ends in an assignment of the string (0x0060FB60).
		budget.GetDepartmentName(name);
		department.name = TextOf(name);
		department.expenses = budget.GetTotalExpenses();
		department.income = budget.GetTotalIncome();
		const SC4Percentage* const funding = budget.GetFundingPercentage();
		const SC4Percentage* const highest = budget.GetMaxAllowedFundingPercentage();
		if (funding) department.funding = funding->percentage;
		if (highest) department.highestFunding = highest->percentage;
		department.canChange = funding && highest && highest->percentage > 0.0f && !budget.GetIsFixedFunding() && budget.GetIdealMonthlyFunding() != 0;
		return department;
	}

	void ReadDepartments(cISC4BudgetSimulator& simulator, std::vector<Department>& departments)
	{
		departments.clear();
		for (const uint32_t group : kDepartmentGroups)
		{
			SC4Vector<cISC4DepartmentBudget*> budgets;
			simulator.GetDepartmentBudgetsInGroup(group, budgets);
			for (cISC4DepartmentBudget* const budget : budgets) if (budget) departments.push_back(ReadDepartment(*budget));
		}
	}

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
		data.offer = { loanOfPlayer, 0, 0 };
		if (loanOfPlayer > 0) data.offer = { loanOfPlayer, simulator.GetMonthlyPaymentForLoan(loanOfPlayer), simulator.GetFullCostOfLoan(loanOfPlayer) };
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

bool Budget::Read(cISC4City& city, int64_t loan, Data& data)
{
	cISC4BudgetSimulator* const simulator = city.GetBudgetSimulator();
	cISC4OrdinanceSimulator* const ordinances = city.GetOrdinanceSimulator();
	if (!simulator || !ordinances) return false;
	data.funds = simulator->GetTotalFunds();
	data.income = simulator->GetTotalMonthlyIncome();
	data.expenses = simulator->GetTotalMonthlyExpense();
	for (std::size_t n = 0; n < kTaxes; ++n)
		data.taxes[n] = { simulator->GetTaxRate(static_cast<uint32_t>(n)), simulator->GetTaxIncome(static_cast<int32_t>(n)) };
	ReadDepartments(*simulator, data.departments);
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
	case Change::Kind::Ordinances:
		// One can become unavailable after the player ticked it. The game does not check that.
		for (const auto& [id, isOn] : change.ordinances) if (ordinances->IsOrdinanceAvailable(id)) ordinances->SetOrdinanceOn(id, isOn);
		break;
	case Change::Kind::Loan:
		simulator->IssueBond(static_cast<uint32_t>(change.amount));
		break;
	case Change::Kind::None:
	case Change::Kind::Deal:      // see DealReader.cpp
	case Change::Kind::Details:
		break;
	}
}
