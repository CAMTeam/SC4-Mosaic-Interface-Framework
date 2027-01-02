#include "budget/BudgetPanel.h"
#include "core/Theme.h"

#include <algorithm>

namespace
{
	using namespace Budget;
	using City::Get;
	using City::Text;

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 640.0f;
		constexpr float kHeight = 576.0f;
		constexpr float kHeader = 44.0f;
		constexpr float kSummary = 66.0f;
		constexpr float kTabs = 36.0f;
		constexpr float kRow = 32.0f;
		constexpr float kPadding = 14.0f;
		constexpr float kText = 17.0f;
		constexpr float kSmallText = 14.0f;
		constexpr float kSlider = 200.0f;
		constexpr float kTax = 26.0f;            // rows of the taxes: all of them fit without a scroll bar
		constexpr float kPeriod = 84.0f;        // the buttons for the month and the year
		constexpr float kButton = 26.0f;
		constexpr float kDealRow = 46.0f;
		constexpr float kGap = 8.0f;
		constexpr float kLine = 24.0f;
		constexpr float kIndent = 24.0f;
		constexpr float kFunding = 140.0f;      // the slider
		constexpr float kFundingEnd = 176.0f;   // from there to the right: percents and money
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

	float WidthOf(const std::string& text) { return ImGui::CalcTextSize(text.c_str()).x; }

	void TextRight(ImDrawList* draw, float right, float middle, ImU32 colour, const std::string& text)
	{
		Theme::TextAt(draw, right - WidthOf(text), middle, colour, text);
	}

	Text LabelOf(uint32_t dealType)
	{
		switch (dealType)
		{
		case kBuyPower: return Text::BuyPower;
		case kSellPower: return Text::SellPower;
		case kBuyWater: return Text::BuyWater;
		case kSellWater: return Text::SellWater;
		case kSendGarbage: return Text::SendGarbage;
		default: return Text::TakeGarbage;
		}
	}

	Text IncomeLabel(bool isYear) { return isYear ? Text::YearIncome : Text::Income; }
	Text ExpensesLabel(bool isYear) { return isYear ? Text::YearExpenses : Text::Expenses; }

	ImU32 ColourOf(int64_t amount) { return amount < 0 ? Theme::palette.bad : amount > 0 ? Theme::palette.good : Theme::palette.quiet; }

	// A bar that the mouse sets. True while the player moves it to another value. `value` goes from 0 to 1.
	bool Slider(ImDrawList* draw, const char* id, ImVec2 from, ImVec2 to, float& value, float scale)
	{
		ImGui::SetCursorScreenPos(from);
		ImGui::InvisibleButton(id, ImVec2(to.x - from.x, to.y - from.y));
		const float before = value;
		if (ImGui::IsItemActive()) value = std::clamp((ImGui::GetIO().MousePos.x - from.x) / (to.x - from.x), 0.0f, 1.0f);
		const float middle = (from.y + to.y) * 0.5f, half = 3.0f * scale;
		const float knob = from.x + (to.x - from.x) * std::clamp(value, 0.0f, 1.0f);
		draw->AddRectFilled(ImVec2(from.x, middle - half), ImVec2(to.x, middle + half), Theme::palette.line);
		draw->AddRectFilled(ImVec2(from.x, middle - half), ImVec2(knob, middle + half), Theme::palette.accent);
		const bool lit = ImGui::IsItemHovered() || ImGui::IsItemActive();
		draw->AddRectFilled(ImVec2(knob - 4.0f * scale, middle - 9.0f * scale), ImVec2(knob + 4.0f * scale, middle + 9.0f * scale), lit ? Theme::palette.strong : Theme::palette.text);
		return value != before;
	}

	// Down: what belongs to the row is shown below it. Right: it is not.
	void Arrow(ImDrawList* draw, ImVec2 centre, bool isOpen, ImU32 colour, float scale)
	{
		const float s = 4.5f * scale;
		if (isOpen) draw->AddTriangleFilled(ImVec2(centre.x - s, centre.y - s * 0.5f), ImVec2(centre.x + s, centre.y - s * 0.5f), ImVec2(centre.x, centre.y + s * 0.7f), colour);
		else draw->AddTriangleFilled(ImVec2(centre.x - s * 0.5f, centre.y - s), ImVec2(centre.x + s * 0.7f, centre.y), ImVec2(centre.x - s * 0.5f, centre.y + s), colour);
	}

	void Hint(const std::string& text, float scale)
	{
		Theme::Tip(text, 12.0f * scale, 380.0f * scale);
	}

	// One line in a row. When it does not fit, the mouse shows all of it.
	void ClippedText(ImDrawList* draw, ImVec2 from, ImVec2 to, float indent, ImU32 colour, const std::string& text, float scale)
	{
		draw->PushClipRect(from, to, true);
		Theme::TextAt(draw, from.x + indent, (from.y + to.y) * 0.5f, colour, text);
		draw->PopClipRect();
		if (from.x + indent + WidthOf(text) > to.x && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(from, to)) Hint(text, scale);
	}

	// A flat button with a text in the middle.
	bool Button(ImDrawList* draw, const char* id, ImVec2 from, ImVec2 to, const std::string& text, bool enabled = true)
	{
		draw->AddRectFilled(from, to, Theme::palette.card);
		draw->AddRect(from, to, Theme::palette.edge);
		const bool clicked = enabled && Theme::HotArea(draw, id, from, to);
		Theme::TextAt(draw, (from.x + to.x - WidthOf(text)) * 0.5f, (from.y + to.y) * 0.5f, enabled ? Theme::palette.strong : Theme::palette.quiet, text);
		return clicked;
	}
}

void Budget::Panel::Close()
{
	open_ = false;
	confirmsLoan_ = false;
	ordinances_.clear();
	amounts_.clear();
	endingDeal_.reset();
	wantedGroup_ = 0;
}

void Budget::Panel::Show(const Target& target)
{
	const Page page = target.page.value_or(page_);
	if (page != page_) { confirmsLoan_ = false; endingDeal_.reset(); }
	Show(page);
	closedGroups_.erase(target.group);
	wantedGroup_ = target.group;
}

// The amounts of the game are for a month. The original shows twelve of them for the year of a single line.
std::string Budget::Panel::MoneyOf(const Frame& frame, int64_t amountOfMonth) const { return Money(amountOfMonth * frame.months, true, frame.style); }

Budget::Change Budget::Panel::Draw(const Data& data, const City::Texts& texts, Population::NumberStyle style, float reserved, float bottom, float scale)
{
	if (!open_) return {};
	ImGui::PushFont(nullptr, Size::kText * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 0.0f);
	const Theme::ImGuiColours colours;

	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const ImVec2 size(std::min(Size::kWidth * scale, screen.x - reserved * 2.0f), std::min(Size::kHeight * scale, bottom));
	const ImVec2 at((screen.x - size.x) * 0.5f, bottom - size.y);
	Frame frame{ data, texts, style, scale, nullptr, {}, showsYear_ ? 12 : 1 };
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin("##SC4MosaicBudget", nullptr, kWindowFlags))
	{
		frame.draw = ImGui::GetWindowDrawList();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		frame.draw->AddRectFilled(at, end, Theme::palette.panel);
		DrawHeader(frame, at, size.x);
		frame.draw->AddRect(at, end, Theme::palette.edge);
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
			case Page::Neighbours: DrawDeals(frame, from, width); break;
			}
		}
		ImGui::EndChild();
		ImGui::PopID();
	}
	ImGui::End();
	ImGui::PopStyleVar(5);
	ImGui::PopFont();
	return frame.change;
}

void Budget::Panel::DrawHeader(Frame& frame, ImVec2 at, float width)
{
	const float height = Size::kHeader * frame.scale;
	const float middle = at.y + height * 0.5f;
	const ImVec2 end(at.x + width, at.y + height);
	frame.draw->AddRectFilled(at, end, Theme::palette.header);
	Theme::TextAt(frame.draw, at.x + Size::kPadding * frame.scale, middle, Theme::palette.accent, Get(frame.texts, Text::Budget));
	const ImVec2 cross(end.x - height, at.y);
	if (Theme::HotArea(frame.draw, "close", cross, end)) Close();
	Theme::Cross(frame.draw, ImVec2(cross.x + height * 0.5f, middle), height * 0.15f, frame.scale);
	DrawPeriods(frame, cross.x, middle);
}

// Whether the amounts are for a month or for a year.
void Budget::Panel::DrawPeriods(Frame& frame, float right, float middle)
{
	const float half = Size::kButton * 0.5f * frame.scale, width = Size::kPeriod * frame.scale;
	float x = right - width * 2.0f;
	for (const bool isYear : { false, true })
	{
		const ImVec2 from(x, middle - half), to(x + width, middle + half);
		if (isYear == showsYear_) frame.draw->AddRectFilled(from, to, Theme::palette.open);
		if (Button(frame.draw, isYear ? "year" : "month", from, to, Get(frame.texts, isYear ? Text::Annual : Text::Monthly))) showsYear_ = isYear;
		if (isYear && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) Hint(Get(frame.texts, Text::AboutAnnual), frame.scale);
		x += width;
	}
}

void Budget::Panel::DrawSummary(Frame& frame, ImVec2 at, float width)
{
	struct Column { Text label; int64_t amount; bool withSign; };
	const Data& data = frame.data;
	const bool isYear = frame.months > 1;
	const int64_t income = isYear ? data.year.income : data.income, expenses = isYear ? data.year.expenses : data.expenses;
	const Column columns[] = { { Text::Funds, data.funds, false }, { IncomeLabel(isYear), income, true }, { ExpensesLabel(isYear), -expenses, true },
		{ isYear ? Text::YearBalance : Text::Balance, income - expenses, true },
		{ isYear ? Text::YearEndCash : Text::MonthEndCash, isYear ? YearEndCash(data) : MonthEndCash(data), false } };
	const float step = width / static_cast<float>(std::size(columns));
	float x = at.x + Size::kPadding * frame.scale;
	for (const Column& column : columns)
	{
		frame.draw->AddText(nullptr, Size::kSmallText * frame.scale, ImVec2(x, at.y + 12.0f * frame.scale), Theme::palette.quiet, Get(frame.texts, column.label).c_str());
		Theme::TextAt(frame.draw, x, at.y + 42.0f * frame.scale, column.withSign || column.amount < 0 ? ColourOf(column.amount) : Theme::palette.strong,
			Money(column.amount, column.withSign, frame.style));
		x += step;
	}
}

void Budget::Panel::DrawTabs(Frame& frame, ImVec2 at, float width)
{
	constexpr Text labels[] = { Text::Taxes, Text::Departments, Text::Ordinances, Text::Loans, Text::Neighbours };
	const float height = Size::kTabs * frame.scale;
	const float step = width / static_cast<float>(std::size(labels));
	for (std::size_t n = 0; n < std::size(labels); ++n)
	{
		const ImVec2 from(at.x + step * static_cast<float>(n), at.y), to(from.x + step, at.y + height);
		const bool isOpen = static_cast<std::size_t>(page_) == n;
		if (isOpen) frame.draw->AddRectFilled(from, to, Theme::palette.open);
		const std::string& label = Get(frame.texts, labels[n]);
		ImGui::PushID(static_cast<int>(n));
		if (Theme::HotArea(frame.draw, "tab", from, to)) { page_ = static_cast<Page>(n); confirmsLoan_ = false; endingDeal_.reset(); wantedGroup_ = 0; }
		ImGui::PopID();
		Theme::TextAt(frame.draw, (from.x + to.x - WidthOf(label)) * 0.5f, (from.y + to.y) * 0.5f, isOpen ? Theme::palette.strong : Theme::palette.text, label);
	}
	frame.draw->AddLine(ImVec2(at.x, at.y + height), ImVec2(at.x + width, at.y + height), Theme::palette.line);
}

void Budget::Panel::DrawTaxes(Frame& frame, ImVec2 at, float width)
{
	constexpr struct { Text label; TaxClass taxes; } classes[] = {
		{ Text::TaxesResidential, kResidentialTaxes }, { Text::TaxesCommercial, kCommercialTaxes }, { Text::TaxesIndustrial, kIndustrialTaxes } };
	float top = at.y;
	int64_t total = 0;
	for (const auto& [label, taxes] : classes)
	{
		const int64_t sum = TaxIncomeOf(frame.data, taxes);
		total += sum;
		top = DrawHeading(frame, ImVec2(at.x, top), width, label, sum, Size::kLine);
		for (std::size_t n = taxes.first; n < taxes.first + taxes.count; ++n) top = DrawTax(frame, ImVec2(at.x, top), width, n);
	}
	top = DrawHeading(frame, ImVec2(at.x, top), width, Text::Taxes, total, Size::kLine);
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, top - at.y));
}

float Budget::Panel::DrawTax(Frame& frame, ImVec2 at, float width, std::size_t group)
{
	const Tax& tax = frame.data.taxes[group];
	const float bottom = at.y + Size::kTax * frame.scale, middle = (at.y + bottom) * 0.5f;
	const float slider = at.x + 90.0f * frame.scale, sliderEnd = slider + Size::kSlider * 1.4f * frame.scale;
	Theme::TextAt(frame.draw, at.x + 4.0f * frame.scale, middle, Theme::palette.text, TaxName(group));
	float value = tax.rate / kHighestTax;
	ImGui::PushID(static_cast<int>(group));
	if (Slider(frame.draw, "rate", ImVec2(slider, at.y), ImVec2(sliderEnd, bottom), value, frame.scale))
		if (const auto rate = TaxAt(value, tax.rate)) frame.change = { Change::Kind::Tax, static_cast<uint32_t>(group), *rate, 0, {} };
	ImGui::PopID();
	TextRight(frame.draw, sliderEnd + 80.0f * frame.scale, middle, Theme::palette.strong, Percent(tax.rate, 1, frame.style));
	TextRight(frame.draw, at.x + width, middle, ColourOf(tax.income), MoneyOf(frame, tax.income));
	return bottom;
}

void Budget::Panel::DrawDepartments(Frame& frame, ImVec2 at, float width)
{
	ImVec2 next = at;
	for (const Group& group : frame.data.groups) next.y = DrawGroup(frame, next, width, group);
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, next.y - at.y));
}

float Budget::Panel::DrawGroup(Frame& frame, ImVec2 at, float width, const Group& group)
{
	const auto isOfGroup = [&](const Department& department) { return department.group == group.id && IsShown(department); };
	const std::vector<Department>& departments = frame.data.departments;
	if (std::none_of(departments.begin(), departments.end(), isOfGroup)) return at.y;

	const float row = Size::kRow * frame.scale;
	const ImVec2 end(at.x + width, at.y + row);
	const float middle = at.y + row * 0.5f;
	const int64_t balance = BalanceOf(departments, group.id);
	frame.draw->AddRectFilled(at, end, Theme::palette.header);
	ImGui::PushID(static_cast<int>(group.id));
	if (Theme::HotArea(frame.draw, "group", at, end) && closedGroups_.erase(group.id) == 0) closedGroups_.insert(group.id);
	ImGui::PopID();
	const bool isOpen = closedGroups_.count(group.id) == 0;
	Arrow(frame.draw, ImVec2(at.x + 12.0f * frame.scale, middle), isOpen, Theme::palette.accent, frame.scale);
	Theme::TextAt(frame.draw, at.x + Size::kIndent * frame.scale, middle, Theme::palette.accent, group.name);
	TextRight(frame.draw, end.x, middle, ColourOf(balance), MoneyOf(frame, balance));
	if (wantedGroup_ == group.id)
	{
		ImGui::SetScrollFromPosY(at.y - ImGui::GetWindowPos().y, 0.0f);
		wantedGroup_ = 0;
	}

	ImVec2 next(at.x, end.y);
	if (isOpen)
		for (const Department& department : departments) if (isOfGroup(department)) next.y = DrawDepartment(frame, next, width, department);
	return next.y + Size::kGap * frame.scale;
}

std::optional<float> Budget::Panel::DrawFunding(Frame& frame, ImVec2 at, float width, float funding, float highestFunding)
{
	const float row = Size::kRow * frame.scale;
	const float end = at.x + width - Size::kFundingEnd * frame.scale, begin = end - Size::kFunding * frame.scale;
	float value = highestFunding > 0.0f ? funding / highestFunding : 0.0f;
	const bool isMoved = Slider(frame.draw, "funding", ImVec2(begin, at.y), ImVec2(end, at.y + row), value, frame.scale);
	TextRight(frame.draw, end + 60.0f * frame.scale, at.y + row * 0.5f, funding < 0.995f ? Theme::palette.bad : Theme::palette.strong, Percent(funding * 100.0f, 0, frame.style));
	return isMoved ? FundingAt(value, funding, highestFunding) : std::nullopt;
}

float Budget::Panel::DrawDepartment(Frame& frame, ImVec2 at, float width, const Department& department)
{
	const float row = Size::kRow * frame.scale;
	const float middle = at.y + row * 0.5f;
	const float nameEnd = at.x + width - (Size::kFundingEnd + (department.canChange ? Size::kFunding + 12.0f : 0.0f)) * frame.scale;
	const bool showsBuildings = department.hasBuildings && departmentWithBuildings_ == department.id;
	ImGui::PushID(static_cast<int>(department.id));
	if (department.hasBuildings)
	{
		// As the eye of the original window.
		if (Theme::HotArea(frame.draw, "department", at, ImVec2(nameEnd, at.y + row))) departmentWithBuildings_ = showsBuildings ? 0 : department.id;
		if (!showsBuildings && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) Hint(Get(frame.texts, Text::EachBuilding), frame.scale);
		Arrow(frame.draw, ImVec2(at.x + 12.0f * frame.scale, middle), showsBuildings, Theme::palette.text, frame.scale);
	}
	ClippedText(frame.draw, at, ImVec2(nameEnd, at.y + row), Size::kIndent * frame.scale, Theme::palette.strong, department.name, frame.scale);
	if (department.canChange)
		if (const auto funding = DrawFunding(frame, at, width, department.funding, department.highestFunding))
		{
			frame.change.kind = Change::Kind::Funding;
			frame.change.id = department.id;
			frame.change.value = *funding;
		}
	const int64_t balance = department.income - department.expenses;
	TextRight(frame.draw, at.x + width, middle, ColourOf(balance), MoneyOf(frame, balance));

	ImVec2 next(at.x, at.y + row);
	for (const Line& line : department.lines) next.y = DrawLine(frame, next, width, line);
	if (showsBuildings) for (const Building& building : department.buildings) next.y = DrawBuilding(frame, next, width, department, building);
	ImGui::PopID();
	return next.y;
}

float Budget::Panel::DrawLine(Frame& frame, ImVec2 at, float width, const Line& line)
{
	const float row = Size::kLine * frame.scale;
	const float middle = at.y + row * 0.5f;
	const float count = at.x + width - Size::kFundingEnd * frame.scale;
	ClippedText(frame.draw, at, ImVec2(count - 70.0f * frame.scale, at.y + row), Size::kIndent * 1.6f * frame.scale, Theme::palette.quiet, line.name, frame.scale);
	if (line.count) TextRight(frame.draw, count, middle, Theme::palette.quiet, Population::FormatNumber(*line.count, frame.style));
	// Darker than the sum of the department.
	TextRight(frame.draw, at.x + width, middle, line.income > 0 ? Theme::palette.good : Theme::palette.quiet, MoneyOf(frame, line.income));
	return at.y + row;
}

float Budget::Panel::DrawBuilding(Frame& frame, ImVec2 at, float width, const Department& department, const Building& building)
{
	const float row = Size::kRow * frame.scale;
	const float middle = at.y + row * 0.5f;
	const float usageEnd = at.x + width - (Size::kFundingEnd + Size::kFunding + 12.0f) * frame.scale;
	const float nameEnd = building.usage.empty() ? usageEnd : usageEnd - WidthOf(building.usage) - 10.0f * frame.scale;
	ImGui::PushID(reinterpret_cast<const void*>(static_cast<uintptr_t>(building.id)));
	ImGui::PushID(static_cast<int>(building.purpose));
	ClippedText(frame.draw, at, ImVec2(nameEnd, at.y + row), Size::kIndent * 1.6f * frame.scale, Theme::palette.text, building.name, frame.scale);
	TextRight(frame.draw, usageEnd, middle, Theme::palette.quiet, building.usage);
	const auto funding = department.highestFunding > 0.0f ? DrawFunding(frame, at, width, building.funding, department.highestFunding) : std::nullopt;
	if (funding)
	{
		frame.change.kind = Change::Kind::BuildingFunding;
		frame.change.id = department.id;
		frame.change.value = *funding;
		frame.change.building = building.id;
		frame.change.purpose = building.purpose;
	}
	TextRight(frame.draw, at.x + width, middle, ColourOf(-building.expenses), MoneyOf(frame, -building.expenses));
	ImGui::PopID();
	ImGui::PopID();
	return at.y + row;
}

bool Budget::Panel::IsTicked(const Ordinance& ordinance) const
{
	const auto waiting = ordinances_.find(ordinance.id);
	return waiting == ordinances_.end() ? ordinance.isOn : waiting->second;
}

float Budget::Panel::DrawHeading(Frame& frame, ImVec2 at, float width, Text label, int64_t money, float height)
{
	const float row = height * frame.scale;
	const ImVec2 end(at.x + width, at.y + row);
	frame.draw->AddRectFilled(at, end, Theme::palette.header);
	Theme::TextAt(frame.draw, at.x + 4.0f * frame.scale, at.y + row * 0.5f, Theme::palette.accent, Get(frame.texts, label));
	TextRight(frame.draw, end.x, at.y + row * 0.5f, ColourOf(money), MoneyOf(frame, money));
	return end.y;
}

void Budget::Panel::DrawOrdinance(Frame& frame, ImVec2 at, float width, const Ordinance& ordinance)
{
	const float row = Size::kRow * frame.scale;
	const float box = 16.0f * frame.scale;
	const float right = at.x + width;
	const float once = right - 110.0f * frame.scale;
	const float middle = at.y + row * 0.5f;
	const bool isOn = IsTicked(ordinance);
	ImGui::PushID(static_cast<int>(ordinance.id));
	if (Theme::HotArea(frame.draw, "ordinance", at, ImVec2(right, at.y + row)))
	{
		if (!isOn == ordinance.isOn) ordinances_.erase(ordinance.id);
		else ordinances_[ordinance.id] = !isOn;
	}
	ImGui::PopID();
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && !ordinance.description.empty()) Hint(ordinance.description, frame.scale);

	const ImVec2 corner(at.x + 4.0f * frame.scale, middle - box * 0.5f);
	const ImVec2 end(corner.x + box, corner.y + box);
	if (isOn) frame.draw->AddRectFilled(corner, end, Theme::palette.accent);
	frame.draw->AddRect(corner, end, Theme::palette.quiet);
	std::string cost;
	if (isOn != ordinance.isOn && ordinance.incomeOfSwitching != 0)
		cost = Get(frame.texts, Text::OneTimeCost) + " " + Money(ordinance.incomeOfSwitching, true, frame.style);
	const float nameEnd = (cost.empty() ? once : once - WidthOf(cost)) - 12.0f * frame.scale;
	frame.draw->PushClipRect(ImVec2(end.x, at.y), ImVec2(nameEnd, at.y + row), true);
	Theme::TextAt(frame.draw, end.x + 12.0f * frame.scale, middle, isOn ? Theme::palette.strong : Theme::palette.text, ordinance.name);
	frame.draw->PopClipRect();
	TextRight(frame.draw, once, middle, ColourOf(ordinance.incomeOfSwitching), cost);
	// Coloured when it is off too: the player wants to know what it would do.
	TextRight(frame.draw, right, middle, ColourOf(ordinance.income), MoneyOf(frame, ordinance.income));
}

void Budget::Panel::DrawOrdinances(Frame& frame, ImVec2 at, float width)
{
	const float right = at.x + width;
	float top = at.y;
	for (const bool earns : { true, false })
	{
		int64_t money = 0;
		bool isEmpty = true;
		for (const Ordinance& ordinance : frame.data.ordinances)
			if (ordinance.earns == earns) { isEmpty = false; if (IsTicked(ordinance)) money += ordinance.income; }
		if (isEmpty) continue;
		top = DrawHeading(frame, ImVec2(at.x, top), width, earns ? IncomeLabel(frame.months > 1) : ExpensesLabel(frame.months > 1), money, Size::kRow);
		for (const Ordinance& ordinance : frame.data.ordinances)
			if (ordinance.earns == earns) { DrawOrdinance(frame, ImVec2(at.x, top), width, ordinance); top += Size::kRow * frame.scale; }
		top += Size::kGap * frame.scale;
	}
	if (!frame.data.ordinances.empty())
	{
		// As in the original window nothing happens before this: some ordinances cost money every time they are switched.
		const std::string& apply = Get(frame.texts, Text::Apply);
		top += 6.0f * frame.scale;
		const float buttonEnd = top + Size::kButton * frame.scale;
		const float buttonLeft = right - WidthOf(apply) - Size::kPadding * 2.0f * frame.scale;
		if (Button(frame.draw, "apply", ImVec2(buttonLeft, top), ImVec2(right, buttonEnd), apply, !ordinances_.empty()))
		{
			frame.change = { Change::Kind::Ordinances, 0, 0.0f, 0, ordinances_ };
			ordinances_.clear();
		}
		top = buttonEnd;
	}
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, top - at.y + Size::kPadding * frame.scale));
}

void Budget::Panel::DrawLoans(Frame& frame, ImVec2 at, float width)
{
	const float row = Size::kRow * frame.scale;
	float top = at.y;
	const auto line = [&](Text label, int64_t amount)
	{
		Theme::TextAt(frame.draw, at.x, top + row * 0.5f, Theme::palette.text, Get(frame.texts, label));
		TextRight(frame.draw, at.x + width, top + row * 0.5f, Theme::palette.strong, Money(amount, false, frame.style));
		top += row;
	};
	line(Text::Borrowed, frame.data.borrowed);
	line(Text::BorrowingLimit, frame.data.borrowingLimit);
	top = DrawNewLoan(frame, ImVec2(at.x, top), width);
	frame.draw->AddLine(ImVec2(at.x, top), ImVec2(at.x + width, top), Theme::palette.line);
	top = DrawLoanList(frame, ImVec2(at.x, top + 6.0f * frame.scale), width);
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, top - at.y + Size::kPadding * frame.scale));
}

float Budget::Panel::DrawNewLoan(Frame& frame, ImVec2 at, float width)
{
	const Data& data = frame.data;
	loan_ = LoanAfterStep(data, loan_, 0);
	const float button = Size::kButton * frame.scale, gap = 6.0f * frame.scale;
	const float top = at.y + gap, end = top + button;
	const float amountLeft = at.x + button + gap, amountRight = amountLeft + 130.0f * frame.scale;
	const bool possible = loan_ > 0;
	if (!possible) confirmsLoan_ = false;
	// With Shift ten steps at once.
	const int step = ImGui::GetIO().KeyShift ? 10 : 1;
	const int64_t before = loan_;
	if (Button(frame.draw, "less", ImVec2(at.x, top), ImVec2(at.x + button, end), "-", possible)) loan_ = LoanAfterStep(data, loan_, -step);
	TextRight(frame.draw, amountRight - gap, (top + end) * 0.5f, possible ? Theme::palette.strong : Theme::palette.quiet, Money(loan_, false, frame.style));
	if (Button(frame.draw, "more", ImVec2(amountRight, top), ImVec2(amountRight + button, end), "+", possible)) loan_ = LoanAfterStep(data, loan_, step);
	if (loan_ != before) confirmsLoan_ = false;

	// A loan cannot be given back, so a second button must confirm it. It is in the row below: a double click does nothing.
	const auto buttonWidth = [&](const std::string& text) { return WidthOf(text) + Size::kPadding * 2.0f * frame.scale; };
	const std::string& first = Get(frame.texts, confirmsLoan_ ? Text::Cancel : Text::Borrow);
	const float left = amountRight + button + gap * 3.0f;
	if (Button(frame.draw, "borrow", ImVec2(left, top), ImVec2(left + buttonWidth(first), end), first, possible)) confirmsLoan_ = !confirmsLoan_;
	const float below = end + gap;
	if (confirmsLoan_)
	{
		const std::string& confirm = Get(frame.texts, Text::Confirm);
		const ImVec2 from(at.x + width - buttonWidth(confirm), below);
		if (Button(frame.draw, "confirm", from, ImVec2(at.x + width, below + button), confirm))
		{
			frame.change = { Change::Kind::Loan, 0, 0.0f, loan_, {} };
			confirmsLoan_ = false;
		}
	}

	if (possible && data.offer.amount == loan_)
		Theme::TextAt(frame.draw, at.x, below + button * 0.5f, Theme::palette.quiet, Get(frame.texts, Text::LoanPayment) + " " + Money(-data.offer.payment, true, frame.style) +
			"    " + Get(frame.texts, Text::LoanTerm) + " " + std::to_string(data.offer.months) +
			"    " + Get(frame.texts, Text::LoanTotal) + " " + Money(-data.offer.total, true, frame.style));
	return below + button + gap;
}

float Budget::Panel::DrawLoanList(Frame& frame, ImVec2 at, float width)
{
	const std::vector<Budget::Loan>& loans = frame.data.loans;
	if (loans.empty()) return at.y;
	const float row = Size::kRow * frame.scale;
	float top = at.y;
	const auto line = [&](ImU32 colour, const std::string& amount, const std::string& owed, const std::string& months, const std::string& payment)
	{
		const float middle = top + row * 0.5f;
		TextRight(frame.draw, at.x + width * 0.2f, middle, colour, amount);
		TextRight(frame.draw, at.x + width * 0.45f, middle, colour, owed);
		TextRight(frame.draw, at.x + width * 0.7f, middle, colour, months);
		TextRight(frame.draw, at.x + width, middle, colour, payment);
		top += row;
	};
	line(Theme::palette.quiet, Get(frame.texts, Text::LoanAmount), Get(frame.texts, Text::LoanRemaining), Get(frame.texts, Text::LoanMonths), Get(frame.texts, Text::LoanPayment));
	for (const Budget::Loan& loan : loans)
		line(Theme::palette.strong, Money(loan.amount, false, frame.style), Money(StillToPay(loan), false, frame.style), std::to_string(loan.months), Money(-loan.payment, true, frame.style));
	return top;
}

void Budget::Panel::DrawDeals(Frame& frame, ImVec2 at, float width)
{
	if (!frame.data.hasDeals) return;
	const std::vector<Deal>& deals = frame.data.deals;
	float top = at.y;
	if (deals.empty())
	{
		ImGui::SetCursorScreenPos(ImVec2(at.x, top + Size::kGap * frame.scale));
		ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
		ImGui::PushStyleColor(ImGuiCol_Text, Theme::palette.quiet);
		ImGui::TextUnformatted(Get(frame.texts, Text::NoDeals).c_str());
		ImGui::PopStyleColor();
		ImGui::PopTextWrapPos();
		return;
	}
	for (const bool isSale : { true, false })
	{
		int64_t money = 0;
		bool isEmpty = true;
		for (const Deal& deal : deals) if (IsSale(deal.type) == isSale) { isEmpty = false; money += deal.income; }
		if (isEmpty) continue;
		top = DrawHeading(frame, ImVec2(at.x, top), width, isSale ? IncomeLabel(frame.months > 1) : ExpensesLabel(frame.months > 1), money, Size::kRow);
		for (const Deal& deal : deals)
			if (IsSale(deal.type) == isSale) { DrawDeal(frame, ImVec2(at.x, top), width, deal); top += Size::kDealRow * frame.scale; }
		top += Size::kGap * frame.scale;
	}
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(width, top - at.y));
}

void Budget::Panel::DrawDeal(Frame& frame, ImVec2 at, float width, const Deal& deal)
{
	const DealKey key(deal.type, deal.city);
	const auto chosen = amounts_.find(key);
	int64_t amount = AmountAfterStep(deal, chosen == amounts_.end() ? deal.amount : chosen->second, 0);
	const bool isEnding = deal.isActive && endingDeal_ == key;
	const float scale = frame.scale;
	const float right = at.x + width, middle = at.y + Size::kDealRow * 0.5f * scale, half = Size::kButton * 0.5f * scale;
	const float buttonLeft = right - 104.0f * scale;
	const float moneyRight = buttonLeft - 14.0f * scale;
	const float moreRight = moneyRight - 104.0f * scale;
	const float lessLeft = moreRight - 176.0f * scale;
	ImGui::PushID(static_cast<int>(deal.type));
	ImGui::PushID(static_cast<int>(deal.city));

	frame.draw->PushClipRect(at, ImVec2(lessLeft - 8.0f * scale, at.y + Size::kDealRow * scale), true);
	Theme::TextAt(frame.draw, at.x + 4.0f * scale, middle - 9.0f * scale, deal.isActive ? Theme::palette.strong : Theme::palette.text, Get(frame.texts, LabelOf(deal.type)));
	// Red: a deal with a failure ends soon if the player does nothing.
	frame.draw->AddText(nullptr, Size::kSmallText * scale, ImVec2(at.x + 4.0f * scale, middle + 3.0f * scale), deal.isFixed ? Theme::palette.bad : Theme::palette.quiet, deal.neighbour.c_str());
	frame.draw->PopClipRect();
	ImGui::SetCursorScreenPos(at);
	ImGui::Dummy(ImVec2(lessLeft - 8.0f * scale - at.x, Size::kDealRow * scale));
	if (ImGui::IsItemHovered(deal.isFixed ? ImGuiHoveredFlags_None : ImGuiHoveredFlags_DelayNormal))
		Hint(deal.isFixed ? deal.neighbour + "\n" + Get(frame.texts, Text::DealAtRisk) : deal.neighbour, scale);

	const auto button = [&](const char* id, float left, float end, const std::string& text, bool enabled = true) {
		return Button(frame.draw, id, ImVec2(left, middle - half), ImVec2(end, middle + half), text, enabled); };
	const float square = Size::kButton * scale;
	if (!isEnding)
	{
		const int64_t before = amount;
		if (button("less", lessLeft, lessLeft + square, "-", !deal.isFixed)) amount = AmountAfterStep(deal, amount, -1);
		if (button("more", moreRight - square, moreRight, "+", !deal.isFixed)) amount = AmountAfterStep(deal, amount, 1);
		if (amount != before) amounts_[key] = amount;
		TextRight(frame.draw, moreRight - square - 8.0f * scale, middle, deal.isActive ? Theme::palette.strong : Theme::palette.text, AmountText(deal, amount, frame.style));
		const int64_t income = IncomeOf(deal, amount);
		TextRight(frame.draw, moneyRight, middle, ColourOf(income), MoneyOf(frame, income));
	}

	const auto apply = [&](int64_t wanted) {
		frame.change.kind = Change::Kind::Deal;
		frame.change.id = deal.type;
		frame.change.city = deal.city;
		frame.change.amount = wanted;
		amounts_.erase(key);
		endingDeal_.reset();
	};
	// To end a deal a second button must confirm it, in another place: a double click does nothing.
	if (isEnding && button("confirm", lessLeft, moneyRight, Get(frame.texts, Text::ConfirmEndDeal))) apply(0);
	if (!deal.isActive) { if (button("start", buttonLeft, right, Get(frame.texts, Text::StartDeal))) apply(amount); }
	else if (amount != deal.amount && !isEnding) { if (button("apply", buttonLeft, right, Get(frame.texts, Text::Apply))) apply(amount); }
	else if (button("end", buttonLeft, right, Get(frame.texts, isEnding ? Text::Cancel : Text::EndDeal)))
	{
		if (isEnding) endingDeal_.reset();
		else endingDeal_ = key;
	}
	ImGui::PopID();
	ImGui::PopID();
}
