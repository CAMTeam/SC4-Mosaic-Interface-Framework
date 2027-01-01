// Draws the window of the budget with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "budget/BudgetModel.h"
#include "city/CityTexts.h"
#include "imgui.h"

#include <set>
#include <utility>

namespace Budget
{
	class Panel
	{
	public:
		void Toggle() { open_ ? Close() : Show(page_); }
		// Forgets what was not applied.
		void Close();
		bool IsOpen() const { return open_; }
		void Show(Page page) { page_ = page; open_ = true; }
		// Also makes the group of departments visible.
		void Show(const Target& target);
		Page CurrentPage() const { return page_; }
		// The amount that the player is thinking of.
		int64_t Loan() const { return loan_; }
		// The department whose buildings the player wants to see. 0: none.
		uint32_t DepartmentWithBuildings() const { return departmentWithBuildings_; }

		// `reserved`: what the small map takes at the right. `bottom`: the window ends above it.
		Change Draw(const Data& data, const City::Texts& texts, Population::NumberStyle style, float reserved, float bottom, float scale);

	private:
		// What the functions below share during one Draw.
		struct Frame
		{
			const Data& data;
			const City::Texts& texts;
			Population::NumberStyle style;
			float scale;
			ImDrawList* draw;
			Change change;
			int64_t months;       // that an amount of a month is shown for: 1, or 12 for a year
		};

		void DrawHeader(Frame& frame, ImVec2 at, float width);
		void DrawSummary(Frame& frame, ImVec2 at, float width);
		void DrawTabs(Frame& frame, ImVec2 at, float width);
		// The name of a part of a page with its money in a month. Returns where its first row begins.
		float DrawHeading(Frame& frame, ImVec2 at, float width, City::Text label, int64_t money, float height);
		std::string MoneyOf(const Frame& frame, int64_t amountOfMonth) const;
		void DrawPeriods(Frame& frame, float right, float middle);
		void DrawTaxes(Frame& frame, ImVec2 at, float width);
		float DrawTax(Frame& frame, ImVec2 at, float width, std::size_t group);   // returns where the next one begins
		void DrawDepartments(Frame& frame, ImVec2 at, float width);
		// These draw a part of the page of departments and return where the next one begins.
		float DrawGroup(Frame& frame, ImVec2 at, float width, const Group& group);
		float DrawDepartment(Frame& frame, ImVec2 at, float width, const Department& department);
		float DrawLine(Frame& frame, ImVec2 at, float width, const Line& line);
		float DrawBuilding(Frame& frame, ImVec2 at, float width, const Department& department, const Building& building);
		// The slider and the percents. What the player wants now, in percent.
		std::optional<float> DrawFunding(Frame& frame, ImVec2 at, float width, float funding, float highestFunding);
		void DrawOrdinances(Frame& frame, ImVec2 at, float width);
		void DrawLoans(Frame& frame, ImVec2 at, float width);
		void DrawDeals(Frame& frame, ImVec2 at, float width);
		void DrawOrdinance(Frame& frame, ImVec2 at, float width, const Ordinance& ordinance);
		void DrawDeal(Frame& frame, ImVec2 at, float width, const Deal& deal);
		bool IsTicked(const Ordinance& ordinance) const;
		// Both return where the next row begins.
		float DrawNewLoan(Frame& frame, ImVec2 at, float width);
		float DrawLoanList(Frame& frame, ImVec2 at, float width);

		bool open_ = false;
		bool showsYear_ = false;
		uint32_t wantedGroup_ = 0;   // to scroll to, 0 for none
		Page page_ = Page::Taxes;
		std::set<uint32_t> closedGroups_;
		uint32_t departmentWithBuildings_ = 0;
		int64_t loan_ = 0;
		bool confirmsLoan_ = false;
		std::map<uint32_t, bool> ordinances_;   // ticked or unticked, but not applied yet
		using DealKey = std::pair<uint32_t, uint32_t>;   // type and city
		std::map<DealKey, int64_t> amounts_;             // chosen, but not applied yet
		std::optional<DealKey> endingDeal_;              // waits for the player to confirm
	};
}
