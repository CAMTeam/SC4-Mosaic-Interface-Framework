// Tests of src/budget/BudgetModel.cpp. Build: see the "windows" job of .github/workflows/tests.yml.

#include "budget/BudgetModel.h"

#include <cstdio>

using namespace Budget;

namespace
{
	constexpr Population::NumberStyle kItalian{ '.', ',' };
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		if (ok) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	void TestTexts()
	{
		Check(Money(-1500, true, kItalian) == "-\xC2\xA7" "1.500", "a cost");
		Check(Money(1500, true, kItalian) == "+\xC2\xA7" "1.500", "an income");
		Check(Money(1500, false, kItalian) == "\xC2\xA7" "1.500" && Money(0, true, kItalian) == "\xC2\xA7" "0", "without a sign");
		Check(Percent(9.0f, 1, kItalian) == "9,0 %" && Percent(8.96f, 1, kItalian) == "9,0 %", "a tax");
		Check(Percent(119.6f, 0, kItalian) == "120 %", "funding");
		Check(TaxName(0)[0] == 'R' && TaxName(11)[0] == 'I' && TaxName(12)[0] == 0, "every tax has a name");
	}

	void TestLoan()
	{
		Data data;
		Check(LoanAfterStep(data, 0, 1) == 0, "no data yet");
		data.loanStep = 5000;
		data.highestLoan = 100000;
		data.borrowingLimit = 120000;
		data.mostLoans = 3;
		Check(LoanAfterStep(data, 0, 0) == 5000, "the smallest loan");
		Check(LoanAfterStep(data, 5000, 1) == 10000 && LoanAfterStep(data, 5000, -1) == 5000, "steps");
		Check(LoanAfterStep(data, 95000, 10) == 100000, "never over the largest loan");
		data.borrowed = 100000;
		Check(LoanAfterStep(data, 95000, 0) == 20000, "nor over what is left of the limit");
		data.borrowed = 118000;
		Check(LoanAfterStep(data, 5000, 0) == 0, "less than one step is left");
		data.borrowed = 0;
		data.loans.resize(3);
		Check(LoanAfterStep(data, 5000, 0) == 0, "too many loans");
	}

	void TestOwed()
	{
		Check(StillToPay({ 50000, 550, 75 }) == 41250, "with interest");
	}

	void TestDeals()
	{
		Check(IsSale(kSellPower) && IsSale(kTakeGarbage) && !IsSale(kBuyWater), "who pays");
		Check(OppositeOf(kSellPower) == kBuyPower && OppositeOf(kBuyPower) == kSellPower && OppositeOf(kSendGarbage) == kTakeGarbage, "the other way");
		Check(DealStep(123456, 1000) == 12000 && DealStep(3500, 1000) == 1000, "steps");
		Check(DealStep(999, 1000) == 0 && DealStep(-5, 1000) == 0 && DealStep(5000, 0) == 0, "no deal");

		Deal deal;
		deal.type = kSellWater;
		Check(AmountAfterStep(deal, 0, 1) == 0 && IncomeOf(deal, 0) == 0, "nothing to choose");
		deal.step = 1000;
		deal.incomes = { 10, 19, 27 };
		Check(AmountAfterStep(deal, 0, 0) == 1000, "a new deal begins with the smallest amount");
		Check(AmountAfterStep(deal, 1000, 1) == 2000 && AmountAfterStep(deal, 3000, 1) == 3000 && AmountAfterStep(deal, 1000, -1) == 1000, "inside the limits");
		Check(AmountAfterStep(deal, 5400, 0) == 3000, "less is possible now than before");
		Check(IncomeOf(deal, 2000) == 19 && IncomeOf(deal, 4000) == 0, "what an amount brings");

		deal.isActive = true;
		deal.amount = 2300;
		deal.income = 21;
		Check(AmountAfterStep(deal, 2300, 0) == 2300 && IncomeOf(deal, 2300) == 21, "a deal between two steps stays");
		Check(AmountAfterStep(deal, 2300, 1) == 3000 && AmountAfterStep(deal, 2300, -1) == 2000, "and goes to the next one");
		Check(AmountAfterStep(deal, 3000, -1) == 2300 && AmountAfterStep(deal, 2000, 1) == 2300, "back to the deal as it is");
		deal.amount = 9500;
		Check(AmountAfterStep(deal, 3000, 1) == 9500 && AmountAfterStep(deal, 9500, -1) == 3000, "a deal above the limit of today");
		Check(AmountAfterStep(deal, 9500, 1) == 9500, "more never gives less");
		deal.amount = 400;
		Check(AmountAfterStep(deal, 1000, -1) == 400 && AmountAfterStep(deal, 400, 1) == 1000, "a deal below the first step");
		Check(AmountAfterStep(deal, 400, -1) == 400, "less never gives more");

		Check(CanBegin(0x81) && CanBegin(0x1) && CanBegin(0x4), "a new proposal, an old one, a deal that ended");
		Check(!CanBegin(0x2) && !CanBegin(0x1 | 0x8) && !CanBegin(0x104), "active, without connection, after a failure");
		Check(CanChangeAmount(0x2) && !CanChangeAmount(0x102) && !CanChangeAmount(0x202), "the game refuses a new amount");

		deal.amount = 2300;
		deal.isFixed = true;
		Check(AmountAfterStep(deal, 2300, 1) == 2300, "not now");

		Check(AmountText(deal, 2300, kItalian) == "2.300 m\xC2\xB3", "water");
		deal.type = kTakeGarbage;
		Check(AmountText(deal, 2300, kItalian) == "23", "garbage");
	}

	void TestSliders()
	{
		Check(TaxAt(0.45f, 7.0f) == 9.0f && TaxAt(0.4524f, 7.0f) == 9.0f && TaxAt(0.4526f, 7.0f) == 9.1f, "tenths of a percent");
		Check(TaxAt(2.0f, 7.0f) == 20.0f && TaxAt(-1.0f, 7.0f) == 0.0f, "never outside");
		Check(!TaxAt(0.45f, 9.0f), "no change");
		Department department;
		department.highestFunding = 1.5f;
		Check(FundingAt(1.0f, department.funding, department.highestFunding) == 150.0f, "a plugin can allow more than 120 percent");
		Check(FundingAt(0.0f, department.funding, department.highestFunding) == 0.0f && !FundingAt(1.0f / 1.5f, department.funding, department.highestFunding), "nothing, and no change");
	}

	void TestTaxNames()
	{
		const char* const names[] = { "R", "R", "R", "CS", "CS", "CS", "CO", "CO", "I-R", "I-D", "I-M", "I-HT" };
		for (std::size_t n = 0; n < kTaxes; ++n) Check(std::string(TaxName(n)).starts_with(names[n]), names[n]);
		for (std::size_t n = 1; n < kTaxes; ++n) Check(std::string(TaxName(n)) != TaxName(n - 1), "different names");
	}

	void TestLines()
	{
		Check(IsLineShown(1, true, 0) && IsLineShown(100, true, 0), "a line of the game stays without money");
		Check(!IsLineShown(0x6FB01C57, true, 0) && IsLineShown(0x6FB01C57, true, 5), "a building that is gone, one that is there");
		Check(!IsLineShown(1, false, 5), "the game hides it");

		Check(IsPermanent(0x6A357B7F, true) && !IsPermanent(0x6A357B7F, false) && !IsPermanent(0x0A5A72D1, true), "departments without money");
		Check(FundingToSet(120.0f, 1.19999993f) == 1.19999993f, "never above the highest of the game");
		Check(FundingToSet(85.0f, 1.2f) == 0.85f && FundingToSet(50.0f, 0.0f) == 0.0f, "below it, and nothing allowed");

		std::vector<Department> departments(3);
		departments[0].group = departments[1].group = 7;
		departments[0].expenses = 300;
		departments[1].income = 120;
		departments[2].group = 8;
		departments[2].income = 1000;
		Check(BalanceOf(departments, 7) == -180 && BalanceOf(departments, 8) == 1000 && BalanceOf(departments, 9) == 0, "the sum of a group");
	}

	void TestDepartments()
	{
		Department department;
		Check(!IsShown(department), "a department without buildings");
		department.canChange = true;
		department.funding = 0.0f;
		Check(IsShown(department), "one that the player closed must stay, to open it again");
		department.canChange = false;
		department.expenses = 10;
		Check(IsShown(department), "with expenses");
	}

	void TestTotals()
	{
		Data data;
		for (std::size_t n = 0; n < kTaxes; ++n) data.taxes[n].income = int64_t(1) << n;
		Check(TaxIncomeOf(data, kResidentialTaxes) == 7 && TaxIncomeOf(data, kCommercialTaxes) == 0xF8 && TaxIncomeOf(data, kIndustrialTaxes) == 0xF00, "homes, offices and shops, industry");
		data.funds = 1000;
		data.income = 300;
		data.expenses = 450;
		Check(MonthEndCash(data) == 850, "after this month");
		// In October: nine months are in the funds already.
		data.year = { 3600, 5400, 2700, 4050 };
		Check(YearEndCash(data) == 550, "after the three months that are left");
	}

	void TestLinks()
	{
		const auto isTo = [](uint32_t button, Page page, uint32_t group = 0) { const auto target = TargetOf(button); return target && target->page == page && target->group == group; };
		Check(isTo(0xAA3AC400, Page::Taxes) && isTo(0xAA3AC500, Page::Taxes), "taxes");
		Check(isTo(0xAA3AC401, Page::Ordinances) && isTo(0xAA3AC509, Page::Ordinances) && isTo(0xAA3AC40A, Page::Neighbours), "ordinances and deals are in the original twice");
		Check(isTo(0xAA3AC404, Page::Departments, 0xAA369059) && isTo(0xAA3AC405, Page::Departments, 0xAA369059), "transportation too");
		Check(isTo(0xAA3AC407, Page::Departments, 0x6A357B7F) && isTo(0xAA3AC50C, Page::Departments, 0xEA597195), "departments");
		Check(isTo(0xAA3AC40D, Page::Loans), "loans");
		Check(TargetOf(0xAA3AC40E) && !TargetOf(0xAA3AC40E)->page && TargetOf(0xAA3AC40F) && TargetOf(0x4A8879CB), "the whole budget, on the page of the last time");
		Check(!TargetOf(0xAA4C353B) && !TargetOf(0) && !TargetOf(0xAA3AC410) && !TargetOf(0xAA3AC4FF), "other buttons of the original, such as Accept");
	}
}

int main()
{
	TestTexts();
	TestLoan();
	TestOwed();
	TestDeals();
	TestSliders();
	TestTaxNames();
	TestLines();
	TestDepartments();
	TestTotals();
	TestLinks();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
