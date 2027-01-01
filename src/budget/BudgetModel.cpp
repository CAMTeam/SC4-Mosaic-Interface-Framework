#include "budget/BudgetModel.h"

#include <algorithm>
#include <cmath>

const char* Budget::TaxName(std::size_t group)
{
	// The order of the tax window of the game, UI script 0xCBC3C2B9 of SimCity_1.dat, controls 0x200 to 0x20B.
	static constexpr const char* kNames[kTaxes] = { "R \xC2\xA7", "R \xC2\xA7\xC2\xA7", "R \xC2\xA7\xC2\xA7\xC2\xA7", "CS \xC2\xA7",
		"CS \xC2\xA7\xC2\xA7", "CS \xC2\xA7\xC2\xA7\xC2\xA7", "CO \xC2\xA7\xC2\xA7", "CO \xC2\xA7\xC2\xA7\xC2\xA7", "I-R", "I-D", "I-M", "I-HT" };
	return group < kTaxes ? kNames[group] : "";
}

std::string Budget::Money(int64_t amount, bool withPlus, Population::NumberStyle style)
{
	const std::string sign = amount < 0 ? "-" : withPlus && amount > 0 ? "+" : "";
	return sign + "\xC2\xA7" + Population::FormatNumber(amount < 0 ? -amount : amount, style);
}

std::string Budget::Percent(float value, int decimals, Population::NumberStyle style)
{
	const int64_t tenths = std::llround(static_cast<double>(value) * (decimals ? 10.0 : 1.0));
	if (!decimals) return std::to_string(tenths) + " %";
	return std::to_string(tenths / 10) + style.decimal + std::to_string(tenths % 10) + " %";
}

int64_t Budget::LoanAfterStep(const Data& data, int64_t amount, int steps)
{
	if (data.loanStep <= 0 || data.loans.size() >= data.mostLoans) return 0;
	const int64_t highest = std::min(data.highestLoan, data.borrowingLimit - data.borrowed);
	const int64_t most = highest / data.loanStep;
	if (most < 1) return 0;
	return std::clamp<int64_t>(amount / data.loanStep + steps, 1, most) * data.loanStep;
}

int64_t Budget::StillToPay(const Loan& loan) { return loan.payment * loan.months; }

std::optional<float> Budget::TaxAt(float position, float rate)
{
	const float wanted = std::round(std::clamp(position, 0.0f, 1.0f) * kHighestTax * 10.0f) / 10.0f;
	return std::fabs(wanted - rate) < 0.05f ? std::nullopt : std::optional<float>(wanted);
}

std::optional<float> Budget::FundingAt(float position, const Department& department)
{
	const float wanted = std::round(std::clamp(position, 0.0f, 1.0f) * department.highestFunding * 100.0f);
	return std::fabs(wanted - department.funding * 100.0f) < 0.5f ? std::nullopt : std::optional<float>(wanted);
}

// One without funding has no expenses, but the player must be able to open it again.
bool Budget::IsShown(const Department& department) { return department.expenses != 0 || department.income != 0 || department.canChange; }
