#include "budget/BudgetPanel.h"
#include "core/Theme.h"

#include <cmath>

namespace
{
	using namespace Budget;
	using City::Get;
	using City::Text;

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 640.0f;
		constexpr float kHeight = 560.0f;
		constexpr float kHeader = 44.0f;
		constexpr float kSummary = 66.0f;
		constexpr float kTabs = 36.0f;
		constexpr float kRow = 32.0f;
		constexpr float kPadding = 14.0f;
		constexpr float kText = 17.0f;
		constexpr float kSmallText = 14.0f;
		constexpr float kSlider = 200.0f;
		constexpr float kButton = 26.0f;
	}

	constexpr ImU32 kGood = IM_COL32(112, 208, 124, 255);
	constexpr ImU32 kBad = IM_COL32(244, 120, 108, 255);

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

	float WidthOf(const std::string& text) { return ImGui::CalcTextSize(text.c_str()).x; }

	void TextRight(ImDrawList* draw, float right, float middle, ImU32 colour, const std::string& text)
	{
		Theme::TextAt(draw, right - WidthOf(text), middle, colour, text);
	}

	ImU32 ColourOf(int64_t amount) { return amount < 0 ? kBad : amount > 0 ? kGood : Theme::kQuiet; }

	// A bar that the mouse sets. True while the player moves it to another value. `value` goes from 0 to 1.
	bool Slider(ImDrawList* draw, const char* id, ImVec2 from, ImVec2 to, float& value, float scale)
	{
		ImGui::SetCursorScreenPos(from);
		ImGui::InvisibleButton(id, ImVec2(to.x - from.x, to.y - from.y));
		const float before = value;
		if (ImGui::IsItemActive()) value = std::clamp((ImGui::GetIO().MousePos.x - from.x) / (to.x - from.x), 0.0f, 1.0f);
		const float middle = (from.y + to.y) * 0.5f, half = 3.0f * scale;
		const float knob = from.x + (to.x - from.x) * std::clamp(value, 0.0f, 1.0f);
		draw->AddRectFilled(ImVec2(from.x, middle - half), ImVec2(to.x, middle + half), Theme::kLine);
		draw->AddRectFilled(ImVec2(from.x, middle - half), ImVec2(knob, middle + half), Theme::kAccent);
		const bool lit = ImGui::IsItemHovered() || ImGui::IsItemActive();
		draw->AddRectFilled(ImVec2(knob - 4.0f * scale, middle - 9.0f * scale), ImVec2(knob + 4.0f * scale, middle + 9.0f * scale), lit ? Theme::kStrong : Theme::kText);
		return value != before;
	}

	// A flat button with a text in the middle.
	bool Button(ImDrawList* draw, const char* id, ImVec2 from, ImVec2 to, const std::string& text, bool enabled = true)
	{
		draw->AddRectFilled(from, to, Theme::kCard);
		draw->AddRect(from, to, Theme::kEdge);
		const bool clicked = enabled && Theme::HotArea(draw, id, from, to);
		Theme::TextAt(draw, (from.x + to.x - WidthOf(text)) * 0.5f, (from.y + to.y) * 0.5f, enabled ? Theme::kStrong : Theme::kQuiet, text);
		return clicked;
	}
}

Budget::Change Budget::Panel::Draw(const Data& data, const City::Texts& texts, Population::NumberStyle style, float bottom, float scale)
{
	if (!open_) return {};
	ImGui::PushFont(nullptr, Size::kText * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 0.0f);
	ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, IM_COL32(0, 0, 0, 0));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, Theme::kEdge);
	ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(0, 0, 0, 0));

	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const ImVec2 size(std::min(Size::kWidth * scale, screen.x), std::min(Size::kHeight * scale, bottom));
	const ImVec2 at((screen.x - size.x) * 0.5f, bottom - size.y);
	Frame frame{ data, texts, style, scale, nullptr, {} };
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin("##SC4MosaicBudget", nullptr, kWindowFlags))
	{
		frame.draw = ImGui::GetWindowDrawList();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		frame.draw->AddRectFilled(at, end, Theme::kPanel);
		DrawHeader(frame, at, size.x);
		frame.draw->AddRect(at, end, Theme::kEdge);
		const float summary = at.y + Size::kHeader * scale;
		const float tabs = summary + Size::kSummary * scale;
		const float page = tabs + Size::kTabs * scale;
		DrawSummary(frame, ImVec2(at.x, summary), size.x);
		DrawTabs(frame, ImVec2(at.x, tabs), size.x);

		ImGui::SetCursorScreenPos(ImVec2(at.x, page));
		ImGui::PushID(static_cast<int>(page_));
		if (ImGui::BeginChild("page", ImVec2(size.x, end.y - page), ImGuiChildFlags_None, ImGuiWindowFlags_NoNav))
		{
			frame.draw = ImGui::GetWindowDrawList();
			const ImVec2 from(ImGui::GetCursorScreenPos().x + Size::kPadding * scale, ImGui::GetCursorScreenPos().y + Size::kPadding * 0.5f * scale);
			const float width = size.x - (Size::kPadding * 2.0f + 10.0f) * scale;
			switch (page_)
			{
			case Page::Taxes: DrawTaxes(frame, from, width); break;
			case Page::Departments: DrawDepartments(frame, from, width); break;
			case Page::Ordinances: DrawOrdinances(frame, from, width); break;
			case Page::Loans: DrawLoans(frame, from, width); break;
			}
		}
		ImGui::EndChild();
		ImGui::PopID();
	}
	ImGui::End();
	ImGui::PopStyleColor(3);
	ImGui::PopStyleVar(5);
	ImGui::PopFont();
	return frame.change;
}

void Budget::Panel::DrawHeader(Frame& frame, ImVec2 at, float width)
{
	const float height = Size::kHeader * frame.scale;
	const float middle = at.y + height * 0.5f;
	const ImVec2 end(at.x + width, at.y + height);
	frame.draw->AddRectFilled(at, end, Theme::kHeader);
	Theme::TextAt(frame.draw, at.x + Size::kPadding * frame.scale, middle, Theme::kAccent, Get(frame.texts, Text::Budget));
	const ImVec2 cross(end.x - height, at.y);
	if (Theme::HotArea(frame.draw, "close", cross, end)) Close();
	Theme::Cross(frame.draw, ImVec2(cross.x + height * 0.5f, middle), height * 0.15f, frame.scale);

	const std::string& details = Get(frame.texts, Text::BudgetDetails);
	const float needed = WidthOf(details) + Size::kPadding * 2.0f * frame.scale;
	const float half = Size::kButton * 0.5f * frame.scale;
	if (Button(frame.draw, "details", ImVec2(cross.x - needed, middle - half), ImVec2(cross.x, middle + half), details)) frame.change.kind = Change::Kind::Details;
}

void Budget::Panel::DrawSummary(Frame& frame, ImVec2 at, float width)
{
	struct Column { Text label; int64_t amount; bool withSign; };
	const Data& data = frame.data;
	const Column columns[] = { { Text::Funds, data.funds, false }, { Text::Income, data.income, true }, { Text::Expenses, -data.expenses, true },
		{ Text::Balance, data.income - data.expenses, true } };
	const float step = width / static_cast<float>(std::size(columns));
	float x = at.x + Size::kPadding * frame.scale;
	for (const Column& column : columns)
	{
		frame.draw->AddText(nullptr, Size::kSmallText * frame.scale, ImVec2(x, at.y + 12.0f * frame.scale), Theme::kQuiet, Get(frame.texts, column.label).c_str());
		Theme::TextAt(frame.draw, x, at.y + 42.0f * frame.scale, column.withSign || column.amount < 0 ? ColourOf(column.amount) : Theme::kStrong,
			Money(column.amount, column.withSign, frame.style));
		x += step;
	}
}

void Budget::Panel::DrawTabs(Frame& frame, ImVec2 at, float width)
{
	constexpr Text labels[] = { Text::Taxes, Text::Departments, Text::Ordinances, Text::Loans };
	const float height = Size::kTabs * frame.scale;
	const float step = width / static_cast<float>(std::size(labels));
	for (std::size_t n = 0; n < std::size(labels); ++n)
	{
		const ImVec2 from(at.x + step * static_cast<float>(n), at.y), to(from.x + step, at.y + height);
		const bool isOpen = static_cast<std::size_t>(page_) == n;
		if (isOpen) frame.draw->AddRectFilled(from, to, Theme::kOpen);
		const std::string& label = Get(frame.texts, labels[n]);
		ImGui::PushID(static_cast<int>(n));
		if (Theme::HotArea(frame.draw, "tab", from, to)) page_ = static_cast<Page>(n);
		ImGui::PopID();
		Theme::TextAt(frame.draw, (from.x + to.x - WidthOf(label)) * 0.5f, (from.y + to.y) * 0.5f, isOpen ? Theme::kStrong : Theme::kText, label);
	}
	frame.draw->AddLine(ImVec2(at.x, at.y + height), ImVec2(at.x + width, at.y + height), Theme::kLine);
}

void Budget::Panel::DrawTaxes(Frame& frame, ImVec2 at, float width)
{
	const float row = Size::kRow * frame.scale;
	const float slider = at.x + 90.0f * frame.scale, sliderEnd = slider + Size::kSlider * 1.4f * frame.scale;
	for (std::size_t n = 0; n < kTaxes; ++n)
	{
		const Tax& tax = frame.data.taxes[n];
		const float top = at.y + row * static_cast<float>(n), middle = top + row * 0.5f;
		Theme::TextAt(frame.draw, at.x, middle, Theme::kText, TaxName(n));
		float value = tax.rate / kHighestTax;
		ImGui::PushID(static_cast<int>(n));
		// Steps of a tenth of a percent, as in the original window.
		if (Slider(frame.draw, "rate", ImVec2(slider, top), ImVec2(sliderEnd, top + row), value, frame.scale))
		{
			const float rate = std::round(value * kHighestTax * 10.0f) / 10.0f;
			if (std::fabs(rate - tax.rate) >= 0.05f) frame.change = { Change::Kind::Tax, static_cast<uint32_t>(n), rate, 0 };
		}
		ImGui::PopID();
		TextRight(frame.draw, sliderEnd + 80.0f * frame.scale, middle, Theme::kStrong, Percent(tax.rate, 1, frame.style));
		TextRight(frame.draw, at.x + width, middle, ColourOf(tax.income), Money(tax.income, true, frame.style));
	}
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, row * static_cast<float>(kTaxes)));
}

void Budget::Panel::DrawDepartments(Frame& frame, ImVec2 at, float width)
{
	const float row = Size::kRow * frame.scale;
	const float right = at.x + width;
	const float sliderEnd = right - 190.0f * frame.scale, slider = sliderEnd - Size::kSlider * 0.8f * frame.scale;
	float top = at.y;
	for (const Department& department : frame.data.departments)
	{
		if (!IsShown(department)) continue;
		const float middle = top + row * 0.5f;
		frame.draw->PushClipRect(ImVec2(at.x, top), ImVec2(slider - 12.0f * frame.scale, top + row), true);
		Theme::TextAt(frame.draw, at.x, middle, Theme::kText, department.name);
		frame.draw->PopClipRect();
		if (!department.isFixed)
		{
			const float highest = std::max(department.highestFunding, 0.01f);
			float value = department.funding / highest;
			ImGui::PushID(static_cast<int>(department.id));
			if (Slider(frame.draw, "funding", ImVec2(slider, top), ImVec2(sliderEnd, top + row), value, frame.scale))
			{
				const float percent = std::round(value * highest * 100.0f);
				if (std::fabs(percent - department.funding * 100.0f) >= 0.5f) frame.change = { Change::Kind::Funding, department.id, percent, 0 };
			}
			ImGui::PopID();
			TextRight(frame.draw, sliderEnd + 70.0f * frame.scale, middle, department.funding < 0.995f ? kBad : Theme::kStrong,
				Percent(department.funding * 100.0f, 0, frame.style));
		}
		const int64_t balance = department.income - department.expenses;
		TextRight(frame.draw, right, middle, ColourOf(balance), Money(balance, true, frame.style));
		top += row;
	}
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, top - at.y + Size::kPadding * frame.scale));
}

void Budget::Panel::DrawOrdinances(Frame& frame, ImVec2 at, float width)
{
	const float row = Size::kRow * frame.scale;
	const float box = 16.0f * frame.scale;
	const float right = at.x + width;
	float top = at.y;
	for (const Ordinance& ordinance : frame.data.ordinances)
	{
		const float middle = top + row * 0.5f;
		ImGui::PushID(static_cast<int>(ordinance.id));
		if (Theme::HotArea(frame.draw, "ordinance", ImVec2(at.x, top), ImVec2(right, top + row)))
			frame.change = { Change::Kind::Ordinance, ordinance.id, ordinance.isOn ? 0.0f : 1.0f, 0 };
		ImGui::PopID();
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && !ordinance.description.empty() && ImGui::BeginTooltip())
		{
			ImGui::PushTextWrapPos(380.0f * frame.scale);
			ImGui::TextUnformatted(ordinance.description.c_str());
			ImGui::PopTextWrapPos();
			ImGui::EndTooltip();
		}
		const ImVec2 corner(at.x + 4.0f * frame.scale, middle - box * 0.5f);
		const ImVec2 end(corner.x + box, corner.y + box);
		if (ordinance.isOn) frame.draw->AddRectFilled(corner, end, Theme::kAccent);
		frame.draw->AddRect(corner, end, Theme::kQuiet);
		Theme::TextAt(frame.draw, end.x + 12.0f * frame.scale, middle, ordinance.isOn ? Theme::kStrong : Theme::kText, ordinance.name);
		TextRight(frame.draw, right, middle, ordinance.isOn ? ColourOf(ordinance.income) : Theme::kQuiet, Money(ordinance.income, true, frame.style));
		top += row;
	}
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, top - at.y + Size::kPadding * frame.scale));
}

void Budget::Panel::DrawLoans(Frame& frame, ImVec2 at, float width)
{
	const Data& data = frame.data;
	const float row = Size::kRow * frame.scale;
	const float right = at.x + width;
	float top = at.y;
	const auto line = [&](Text label, int64_t amount)
	{
		Theme::TextAt(frame.draw, at.x, top + row * 0.5f, Theme::kText, Get(frame.texts, label));
		TextRight(frame.draw, right, top + row * 0.5f, Theme::kStrong, Money(amount, false, frame.style));
		top += row;
	};
	line(Text::Borrowed, data.borrowed);
	line(Text::BorrowingLimit, data.borrowingLimit);

	// A new loan.
	loan_ = LoanAfterStep(data, loan_, 0);
	const float button = Size::kButton * frame.scale, gap = 6.0f * frame.scale;
	const float buttonTop = top + gap, buttonEnd = buttonTop + button;
	const float amountLeft = at.x + button + gap, amountRight = amountLeft + 130.0f * frame.scale;
	const bool possible = loan_ > 0;
	// With Shift ten steps at once.
	const int step = ImGui::GetIO().KeyShift ? 10 : 1;
	if (Button(frame.draw, "less", ImVec2(at.x, buttonTop), ImVec2(at.x + button, buttonEnd), "-", possible)) loan_ = LoanAfterStep(data, loan_, -step);
	TextRight(frame.draw, amountRight - gap, (buttonTop + buttonEnd) * 0.5f, possible ? Theme::kStrong : Theme::kQuiet, Money(loan_, false, frame.style));
	if (Button(frame.draw, "more", ImVec2(amountRight, buttonTop), ImVec2(amountRight + button, buttonEnd), "+", possible)) loan_ = LoanAfterStep(data, loan_, step);
	const std::string& borrow = Get(frame.texts, Text::Borrow);
	const float borrowLeft = amountRight + button + gap * 3.0f;
	if (Button(frame.draw, "borrow", ImVec2(borrowLeft, buttonTop), ImVec2(borrowLeft + WidthOf(borrow) + Size::kPadding * 2.0f * frame.scale, buttonEnd), borrow, possible))
		frame.change = { Change::Kind::Loan, 0, 0.0f, loan_ };
	top = buttonEnd + gap * 2.0f;
	frame.draw->AddLine(ImVec2(at.x, top), ImVec2(right, top), Theme::kLine);
	top += gap;

	const float remaining = at.x + width * 0.45f, months = at.x + width * 0.7f;
	const auto loanRow = [&](const std::string& amount, const std::string& owed, const std::string& time, const std::string& payment, ImU32 colour)
	{
		const float middle = top + row * 0.5f;
		TextRight(frame.draw, at.x + width * 0.2f, middle, colour, amount);
		TextRight(frame.draw, remaining, middle, colour, owed);
		TextRight(frame.draw, months, middle, colour, time);
		TextRight(frame.draw, right, middle, colour, payment);
		top += row;
	};
	if (!data.loans.empty())
		loanRow(Get(frame.texts, Text::LoanAmount), Get(frame.texts, Text::LoanRemaining), Get(frame.texts, Text::LoanMonths), Get(frame.texts, Text::LoanPayment), Theme::kQuiet);
	for (const Loan& loan : data.loans)
		loanRow(Money(loan.amount, false, frame.style), Money(loan.remaining, false, frame.style), std::to_string(loan.months), Money(-loan.payment, true, frame.style), Theme::kStrong);
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, top - at.y + Size::kPadding * frame.scale));
}
