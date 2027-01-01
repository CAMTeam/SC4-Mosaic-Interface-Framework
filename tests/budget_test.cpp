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

	void TestSliders()
	{
		Check(TaxAt(0.45f, 7.0f) == 9.0f && TaxAt(0.4524f, 7.0f) == 9.0f && TaxAt(0.4526f, 7.0f) == 9.1f, "tenths of a percent");
		Check(TaxAt(2.0f, 7.0f) == 20.0f && TaxAt(-1.0f, 7.0f) == 0.0f, "never outside");
		Check(!TaxAt(0.45f, 9.0f), "no change");
		Department department;
		department.highestFunding = 1.5f;
		Check(FundingAt(1.0f, department) == 150.0f, "a plugin can allow more than 120 percent");
		Check(FundingAt(0.0f, department) == 0.0f && !FundingAt(1.0f / 1.5f, department), "nothing, and no change");
	}

	void TestTaxNames()
	{
		const char* const names[] = { "R", "R", "R", "CS", "CS", "CS", "CO", "CO", "I-R", "I-D", "I-M", "I-HT" };
		for (std::size_t n = 0; n < kTaxes; ++n) Check(std::string(TaxName(n)).starts_with(names[n]), names[n]);
		for (std::size_t n = 1; n < kTaxes; ++n) Check(std::string(TaxName(n)) != TaxName(n - 1), "different names");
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
}

int main()
{
	TestTexts();
	TestLoan();
	TestOwed();
	TestSliders();
	TestTaxNames();
	TestDepartments();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
