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

	struct Department
	{
		uint32_t id = 0;
		std::string name;
		int64_t expenses = 0;      // in a month
		int64_t income = 0;
		float funding = 1.0f;      // 1: all it needs
		float highestFunding = 1.2f;
		bool canChange = false;    // the player can set the funding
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
	};

	struct Ordinance
	{
		uint32_t id = 0;
		std::string name;
		std::string description;
		int64_t income = 0;        // in a month, negative for a cost
		int64_t incomeOfSwitching = 0;   // once, for a change now; negative for a cost
		bool isOn = false;
	};

	struct Tax
	{
		float rate = 0.0f;         // percent
		int64_t income = 0;
	};

	struct Data
	{
		int64_t funds = 0;
		int64_t income = 0;        // in a month
		int64_t expenses = 0;
		std::array<Tax, kTaxes> taxes;
		std::vector<Department> departments;
		std::vector<Ordinance> ordinances;
		std::vector<Loan> loans;
		int64_t borrowed = 0;
		int64_t borrowingLimit = 0;
		int64_t loanStep = 0;      // loans are multiples of it
		int64_t highestLoan = 0;
		std::size_t mostLoans = 0;
		Offer offer;
	};

	// What the player did in the window.
	struct Change
	{
		enum class Kind { None, Tax, Funding, Ordinances, Loan, Details };
		Kind kind = Kind::None;
		uint32_t id = 0;       // tax group or department
		float value = 0.0f;    // percent of a tax or of the funding
		int64_t amount = 0;    // of a loan
		std::map<uint32_t, bool> ordinances;   // to switch on or off
	};

	// The letters that SimCity players use; the same in all languages.
	const char* TaxName(std::size_t group);

	std::string Money(int64_t amount, bool withPlus, Population::NumberStyle style);
	std::string Percent(float value, int decimals, Population::NumberStyle style);

	// The loan after a step up or down, never more than the game would give now. 0: no loan is possible.
	int64_t LoanAfterStep(const Data& data, int64_t amount, int steps);

	// With interest.
	int64_t StillToPay(const Loan& loan);

	// What a slider asks for when it is at `position`, from 0 to 1. Nothing when that is what the game has now.
	// Taxes go in tenths of a percent, the funding in percents, as in the original windows.
	std::optional<float> TaxAt(float position, float rate);
	std::optional<float> FundingAt(float position, const Department& department);

	// Departments without any money are not shown.
	bool IsShown(const Department& department);
}
