// Draws the window of the budget with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "budget/BudgetModel.h"
#include "city/CityTexts.h"
#include "imgui.h"

namespace Budget
{
	enum class Page { Taxes, Departments, Ordinances, Loans };

	class Panel
	{
	public:
		void Toggle() { open_ ? Close() : Show(page_); }
		// Forgets what was not applied.
		void Close();
		bool IsOpen() const { return open_; }
		void Show(Page page) { page_ = page; open_ = true; }
		// The amount that the player is thinking of.
		int64_t Loan() const { return loan_; }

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
		};

		void DrawHeader(Frame& frame, ImVec2 at, float width);
		void DrawSummary(Frame& frame, ImVec2 at, float width);
		void DrawTabs(Frame& frame, ImVec2 at, float width);
		void DrawTaxes(Frame& frame, ImVec2 at, float width);
		void DrawDepartments(Frame& frame, ImVec2 at, float width);
		void DrawOrdinances(Frame& frame, ImVec2 at, float width);
		void DrawLoans(Frame& frame, ImVec2 at, float width);
		// Both return where the next row begins.
		float DrawNewLoan(Frame& frame, ImVec2 at, float width);
		float DrawLoanList(Frame& frame, ImVec2 at, float width);

		bool open_ = false;
		Page page_ = Page::Taxes;
		int64_t loan_ = 0;
		bool confirmsLoan_ = false;
		std::map<uint32_t, bool> ordinances_;   // ticked or unticked, but not applied yet
	};
}
