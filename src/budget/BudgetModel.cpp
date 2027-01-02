#include "budget/BudgetModel.h"

#include <algorithm>
#include <cmath>
#include <iterator>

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

int64_t Budget::TaxIncomeOf(const Data& data, TaxClass taxes)
{
	int64_t sum = 0;
	for (std::size_t n = taxes.first; n < taxes.first + taxes.count; ++n) sum += data.taxes[n].income;
	return sum;
}

int64_t Budget::MonthEndCash(const Data& data) { return data.funds + data.income - data.expenses; }

int64_t Budget::YearEndCash(const Data& data)
{
	const Year& year = data.year;
	return data.funds + (year.income - year.incomeUntilNow) - (year.expenses - year.expensesUntilNow);
}

std::optional<Budget::Target> Budget::TargetOf(uint32_t button)
{
	// The buttons of the original window have two numbers each: one for the small sign at the left (4..) and one for the whole
	// line (5..). 0x00768988 to 0x00768E1C say what they open.
	constexpr uint32_t kSigns = 0xAA3AC400, kLines = 0xAA3AC500;
	constexpr uint32_t kExpand = 0x4A8879CB, kCollapse = 0x4A8879DB;
	static const Target targets[] = {
		{ Page::Taxes }, { Page::Ordinances }, { Page::Neighbours },
		{ Page::Departments, 0x0A5A72D1 },                                       // business deals
		{ Page::Departments, 0xAA369059 }, { Page::Departments, 0xAA369059 },    // transportation: income and expenses
		{ Page::Departments, 0x4A357B40 }, { Page::Departments, 0x6A357B7F },    // public safety, health and education
		{ Page::Departments, 0x4A357EAF },                                       // utilities
		{ Page::Ordinances }, { Page::Neighbours },                              // their expenses
		{ Page::Departments, 0x6A357B96 }, { Page::Departments, 0xEA597195 },    // beautification, government
		{ Page::Loans },
		{}, {},                                                                  // the small and the large window
	};
	if (button == kExpand || button == kCollapse) return Target();
	const uint32_t place = button >= kLines ? button - kLines : button - kSigns;
	if (button < kSigns || place >= std::size(targets)) return {};
	return targets[place];
}

int64_t Budget::StillToPay(const Loan& loan) { return loan.payment * loan.months; }

std::optional<float> Budget::TaxAt(float position, float rate)
{
	const float wanted = std::round(std::clamp(position, 0.0f, 1.0f) * kHighestTax * 10.0f) / 10.0f;
	return std::fabs(wanted - rate) < 0.05f ? std::nullopt : std::optional<float>(wanted);
}

std::optional<float> Budget::FundingAt(float position, float funding, float highestFunding)
{
	const float wanted = std::round(std::clamp(position, 0.0f, 1.0f) * highestFunding * 100.0f);
	return std::fabs(wanted - funding * 100.0f) < 0.5f ? std::nullopt : std::optional<float>(wanted);
}

bool Budget::IsSale(uint32_t type) { return (type & 1) != 0; }

uint32_t Budget::OppositeOf(uint32_t type) { return type ^ 1; }

// A new proposal has another flag, 0x80, until it enters the simulator; one that ended has 0x4. Both can begin.
bool Budget::CanBegin(int32_t dealFlags) { return (dealFlags & (kActive | kFailed | kUnderWatch)) == 0; }

bool Budget::CanChangeAmount(int32_t dealFlags) { return (dealFlags & kUnderWatch) == 0; }

int64_t Budget::DealStep(int64_t highest, int64_t smallest)
{
	if (smallest < 1 || highest < smallest) return 0;
	// A tenth of the highest amount, as in the original window, but rounded: the highest amount changes all the time.
	return std::max<int64_t>(highest / 10 / smallest, 1) * smallest;
}

int64_t Budget::AmountAfterStep(const Deal& deal, int64_t amount, int steps)
{
	const int64_t most = static_cast<int64_t>(deal.incomes.size());
	if (deal.step < 1 || most < 1 || deal.isFixed) return deal.amount;
	// The amount of an old deal can be between two steps. The buttons stop there too, so the player can go back to it.
	if (steps == 0 && amount == deal.amount && deal.isActive) return amount;
	const bool isBetween = amount % deal.step != 0;
	const int64_t wanted = amount / deal.step + steps + (isBetween && steps < 0 ? 1 : 0);
	const int64_t next = std::clamp<int64_t>(wanted, 1, most) * deal.step;
	const bool passesDeal = steps > 0 ? amount < deal.amount && (deal.amount < next || next <= amount)
		: steps < 0 && amount > deal.amount && (deal.amount > next || next >= amount);
	if (deal.isActive && passesDeal) return deal.amount;
	// Above the limit of today, or below the first step: there is nothing further in that direction.
	return (steps > 0 && next < amount) || (steps < 0 && next > amount) ? amount : next;
}

int64_t Budget::IncomeOf(const Deal& deal, int64_t amount)
{
	if (deal.isActive && amount == deal.amount) return deal.income;
	const int64_t step = deal.step > 0 ? amount / deal.step : 0;
	return step >= 1 && step <= static_cast<int64_t>(deal.incomes.size()) ? deal.incomes[static_cast<std::size_t>(step - 1)] : 0;
}

std::string Budget::AmountText(const Deal& deal, int64_t amount, Population::NumberStyle style)
{
	// The original window shows a hundredth of the garbage and no unit: property 0x09135482 of the exemplar
	// 0x6534284A, 0xE7E2C2DB, 0xC911E35B in SimCity_1.dat.
	constexpr int64_t kGarbageScale = 100;
	switch (deal.type)
	{
	case kBuyPower: case kSellPower: return Population::FormatNumber(amount, style) + " MWh";
	case kBuyWater: case kSellWater: return Population::FormatNumber(amount, style) + " m\xC2\xB3";
	default: return Population::FormatNumber(amount / kGarbageScale, style);
	}
}

// One without funding has no expenses, but the player must be able to open it again.
bool Budget::IsShown(const Department& department) { return department.isPermanent || department.expenses != 0 || department.income != 0 || department.canChange; }

bool Budget::IsLineShown(uint32_t id, bool isVisible, int64_t money)
{
	constexpr uint32_t kLastFixedLine = 100;   // 0x007898A0
	return isVisible && (id <= kLastFixedLine || money != 0);
}

int64_t Budget::BalanceOf(const std::vector<Department>& departments, uint32_t group)
{
	int64_t balance = 0;
	for (const Department& department : departments) if (department.group == group) balance += department.income - department.expenses;
	return balance;
}

bool Budget::IsPermanent(uint32_t group, bool hasLines)
{
	constexpr uint32_t kBeautification = 0x6A357B96, kGovernment = 0xEA597195, kBusinessDeals = 0x0A5A72D1;
	return hasLines && group != kBeautification && group != kGovernment && group != kBusinessDeals;
}

float Budget::FundingToSet(float percent, float highestFunding) { return std::clamp(percent / 100.0f, 0.0f, std::max(highestFunding, 0.0f)); }
