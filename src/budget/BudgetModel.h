// The budget: what the window shows and what the player changes. No game and no ImGui here, so the tests can run it.
#pragma once
#include "population/PopulationModel.h"

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace Budget
{
	constexpr std::size_t kTaxes = 12;   // the tax groups of the game, 0 to 11
	constexpr float kHighestTax = 20.0f;

	enum class Page { Taxes, Departments, Ordinances, Loans, Neighbours };

	// What a department pays or earns for one kind of building or network.
	struct Line
	{
		uint32_t id = 0;           // in its department
		std::string name;
		int64_t income = 0;        // in a month, negative for a cost
		std::optional<int64_t> count;   // of buildings, when the game shows it
	};

	// A building with a funding of its own.
	struct Building
	{
		uint64_t id = 0;
		uint32_t purpose = 0;      // what the money is for, see DepartmentReader.cpp
		std::string name;
		std::string usage;         // pupils or patients, and how many it can have
		int64_t expenses = 0;      // in a month
		float funding = 1.0f;
	};

	// The departments that one button of the original window shows together.
	struct Group
	{
		uint32_t id = 0;
		std::string name;
	};

	struct Department
	{
		uint32_t id = 0;
		uint32_t group = 0;
		std::string name;
		int64_t expenses = 0;      // in a month
		int64_t income = 0;
		float funding = 1.0f;      // 1: all it needs
		float highestFunding = 1.2f;
		bool canChange = false;    // the player can set the funding
		bool isPermanent = false;  // shown without money too, see IsPermanent
		bool hasBuildings = false; // with a funding of their own
		std::vector<Line> lines;
		std::vector<Building> buildings;   // only for the department that the window asks for
	};

	struct Loan
	{
		int64_t amount = 0;
		int64_t payment = 0;       // in a month
		uint32_t months = 0;
	};

	// What a new loan would cost.
	struct Offer
	{
		int64_t amount = 0;
		int64_t payment = 0;       // in a month
		int64_t total = 0;
		int32_t months = 0;
	};

	struct Ordinance
	{
		uint32_t id = 0;
		std::string name;
		std::string description;
		int64_t income = 0;        // in a month, negative for a cost
		int64_t incomeOfSwitching = 0;   // once, for a change now; negative for a cost
		bool isOn = false;
		bool earns = false;        // the game counts it among the ones that bring money
	};

	// An agreement with a neighbour city, or one that the player can make.
	struct Deal
	{
		uint32_t type = 0;         // the number of the game, see DealType
		uint32_t city = 0;         // the place of the neighbour in the region
		std::string neighbour;
		int64_t amount = 0;        // in a month; 0 when there is no deal
		int64_t income = 0;        // in a month, negative for a cost
		int64_t step = 0;          // the player can choose its multiples
		std::vector<int64_t> incomes;   // of one step, of two and so on
		bool isActive = false;
		bool isFixed = false;      // the game does not let the amount change now
	};

	// The even ones buy and the odd ones sell. For garbage: the city pays to send it away, or is paid to take it.
	enum DealType : uint32_t
	{
		kBuyPower = 0x4773FFE0, kSellPower, kBuyWater, kSellWater, kSendGarbage, kTakeGarbage
	};

	struct Tax
	{
		float rate = 0.0f;         // percent
		int64_t income = 0;
	};

	// From January to December, as the game expects it: what was paid until now, and the rest of the year as this month.
	struct Year
	{
		int64_t income = 0, expenses = 0;
		int64_t incomeUntilNow = 0, expensesUntilNow = 0;
	};

	struct Data
	{
		int64_t funds = 0;
		int64_t income = 0;        // in a month
		int64_t expenses = 0;
		Year year;
		std::array<Tax, kTaxes> taxes;
		std::vector<Group> groups;
		std::vector<Department> departments;
		std::vector<Ordinance> ordinances;
		std::vector<Loan> loans;
		int64_t borrowed = 0;
		int64_t borrowingLimit = 0;
		int64_t loanStep = 0;      // loans are multiples of it
		int64_t highestLoan = 0;
		std::size_t mostLoans = 0;
		Offer offer;
		std::vector<Deal> deals;
		bool hasDeals = false;     // `deals` was read
	};

	// What the player did in the window.
	struct Change
	{
		enum class Kind { None, Tax, Funding, BuildingFunding, Ordinances, Loan, Deal };
		Kind kind = Kind::None;
		uint32_t id = 0;       // tax group, department or type of a deal
		float value = 0.0f;    // percent of a tax or of the funding
		int64_t amount = 0;    // of a loan or a deal; a deal of 0 ends
		std::map<uint32_t, bool> ordinances;   // to switch on or off
		uint32_t city = 0;     // of a deal
		uint64_t building = 0; // with its purpose: the funding of one building of the department `id`
		uint32_t purpose = 0;
	};

	// The letters that SimCity players use; the same in all languages.
	const char* TaxName(std::size_t group);

	std::string Money(int64_t amount, bool withPlus, Population::NumberStyle style);
	std::string Percent(float value, int decimals, Population::NumberStyle style);

	// The loan after a step up or down, never more than the game would give now. 0: no loan is possible.
	int64_t LoanAfterStep(const Data& data, int64_t amount, int steps);

	struct TaxClass { std::size_t first, count; };
	constexpr TaxClass kResidentialTaxes{ 0, 3 }, kCommercialTaxes{ 3, 5 }, kIndustrialTaxes{ 8, 4 };
	int64_t TaxIncomeOf(const Data& data, TaxClass taxes);

	// The funds at the end of this month and of this year, when nothing changes.
	int64_t MonthEndCash(const Data& data);
	int64_t YearEndCash(const Data& data);

	// Where a link in a message of an advisor leads.
	struct Target
	{
		std::optional<Page> page;   // none: the one of the last time
		uint32_t group = 0;         // of departments
	};
	// Such a link says which button of the original window it would press. Nothing for its other buttons.
	std::optional<Target> TargetOf(uint32_t button);

	// With interest.
	int64_t StillToPay(const Loan& loan);

	// What a slider asks for when it is at `position`, from 0 to 1. Nothing when that is what the game has now.
	// Taxes go in tenths of a percent, the funding in percents, as in the original windows.
	std::optional<float> TaxAt(float position, float rate);
	std::optional<float> FundingAt(float position, float funding, float highestFunding);

	// The city is paid for this type of deal.
	bool IsSale(uint32_t type);
	// The type that goes the other way with the same neighbour. The game does not allow both.
	uint32_t OppositeOf(uint32_t type);
	// What the game's state of a deal allows, see DealFlag.
	enum DealFlag : int32_t
	{
		kProposed = 0x1,
		kActive = 0x2,
		kFailed = 0x38,      // no connection, no money or no room for the garbage: the game ends it soon
		kUnderWatch = 0x300  // after a failure; the game refuses another amount for some time
	};
	bool CanBegin(int32_t dealFlags);
	bool CanChangeAmount(int32_t dealFlags);
	// The step between the amounts of a deal: about ten of them, all multiples of `smallest`. 0: no deal is possible.
	int64_t DealStep(int64_t highest, int64_t smallest);
	// The next amount up or down that the player can choose.
	int64_t AmountAfterStep(const Deal& deal, int64_t amount, int steps);
	// What a deal of this amount brings in a month.
	int64_t IncomeOf(const Deal& deal, int64_t amount);
	std::string AmountText(const Deal& deal, int64_t amount, Population::NumberStyle style);

	// Lines of the game itself have small numbers and always stay. One of a building without money is not shown: the
	// building is gone. As in the original window.
	bool IsLineShown(uint32_t id, bool isVisible, int64_t money);

	// What all departments of a group earn or cost together.
	int64_t BalanceOf(const std::vector<Department>& departments, uint32_t group);

	// The original window leaves out departments without money only in the groups of beautification, government and
	// business deals (0x007898A0). `hasLines`: the game has lines for it, shown or not.
	bool IsPermanent(uint32_t group, bool hasLines);
	// What to ask for so that the game accepts it: it ignores the funding of a building above the highest, and its 120 percent
	// can be a little less than 1.2.
	float FundingToSet(float percent, float highestFunding);
	bool IsShown(const Department& department);
}
