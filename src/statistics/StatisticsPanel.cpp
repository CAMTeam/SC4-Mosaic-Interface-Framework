#include "statistics/StatisticsPanel.h"
#include "core/Theme.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
	using namespace Statistics;
	using City::Get;
	using City::Text;

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 980.0f;
		constexpr float kHeight = 540.0f;
		constexpr float kPollsWidth = 760.0f;
		constexpr float kPollsHeight = 470.0f;
		constexpr float kHeader = 44.0f;
		constexpr float kList = 220.0f;
		constexpr float kRow = 27.0f;
		constexpr float kPadding = 14.0f;
		constexpr float kText = 17.0f;
		constexpr float kSmallText = 14.0f;
		constexpr float kPeriods = 30.0f;
		constexpr float kLegend = 210.0f;
		constexpr float kLegendRow = 22.0f;
		constexpr float kSmallestPlot = 240.0f;   // with less room there is no legend
		constexpr float kAxis = 74.0f;       // the numbers at the left of the lines
		constexpr float kMoments = 22.0f;    // the dates below them
		constexpr float kBarName = 190.0f;
		constexpr float kBarValue = 90.0f;
		constexpr float kTallestBar = 30.0f;
		constexpr float kGap = 10.0f;
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

	ImU32 ColourOf(uint32_t colour)
	{
		const uint32_t seen = EasyToSee(colour, Theme::IsLight(Theme::palette.panel));
		return IM_COL32(seen >> 16 & 0xFF, seen >> 8 & 0xFF, seen & 0xFF, 255);
	}

	ImU32 ColourOfScore(float score)
	{
		const ImVec4 from = ImGui::ColorConvertU32ToFloat4(Theme::palette.scores[score < 0.5f ? 0 : 1]);
		const ImVec4 to = ImGui::ColorConvertU32ToFloat4(Theme::palette.scores[score < 0.5f ? 1 : 2]);
		const float part = score < 0.5f ? score * 2.0f : score * 2.0f - 1.0f;
		return ImGui::ColorConvertFloat4ToU32(ImVec4(from.x + (to.x - from.x) * part, from.y + (to.y - from.y) * part, from.z + (to.z - from.z) * part, 1.0f));
	}

	float WidthOf(const std::string& text) { return ImGui::CalcTextSize(text.c_str()).x; }

	void TextRight(ImDrawList* draw, float right, float middle, ImU32 colour, const std::string& text)
	{
		Theme::TextAt(draw, right - WidthOf(text), middle, colour, text);
	}

	void ClippedText(ImDrawList* draw, ImVec2 from, ImVec2 to, ImU32 colour, const std::string& text)
	{
		draw->PushClipRect(from, to, true);
		Theme::TextAt(draw, from.x, (from.y + to.y) * 0.5f, colour, text);
		draw->PopClipRect();
		if (from.x + WidthOf(text) > to.x && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(from, to)) Theme::WholeTextTip(text);
	}

	std::string NameOf(const Moment& moment)
	{
		char text[32]{};
		std::snprintf(text, sizeof(text), "%u/%u", static_cast<unsigned>(moment.month), static_cast<unsigned>(moment.year));
		return text;
	}

	std::optional<float> LastOf(const std::vector<std::optional<float>>& values) { return values.empty() ? std::nullopt : values.back(); }
}

void Statistics::Panel::Draw(const Data& data, const City::Texts& texts, Population::NumberStyle style, const City::Room& room, float scale)
{
	if (!open_) return;
	ImGui::PushFont(nullptr, Size::kText * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 0.0f);
	const Theme::ImGuiColours colours;

	const City::Box place = room.Place((IsPolls() ? Size::kPollsWidth : Size::kWidth) * scale, (IsPolls() ? Size::kPollsHeight : Size::kHeight) * scale);
	const ImVec2 size(place.width, place.height), at = Window().Place(ImVec2(place.left, place.top), size);
	Frame frame{ data, texts, style, scale, nullptr };
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin(IsPolls() ? "##SC4MosaicPolls" : "##SC4MosaicStatistics", nullptr, kWindowFlags))
	{
		frame.draw = ImGui::GetWindowDrawList();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		const float header = Size::kHeader * scale, padding = Size::kPadding * scale;
		frame.draw->AddRectFilled(at, end, Theme::palette.panel);
		DrawHeader(frame, at, size.x);
		frame.draw->AddRect(at, end, Theme::palette.edge);
		if (IsPolls()) DrawPolls(frame, ImVec2(at.x + padding, at.y + header + padding), ImVec2(size.x - padding * 2.0f, size.y - header - padding * 2.0f));
		else DrawGraphs(frame, at, size);
		Window().Follow(header);
	}
	ImGui::End();
	ImGui::PopStyleVar(5);
	ImGui::PopFont();
}

void Statistics::Panel::DrawGraphs(Frame& frame, ImVec2 at, ImVec2 size)
{
	const float list = Size::kList * frame.scale, header = Size::kHeader * frame.scale, padding = Size::kPadding * frame.scale;
	frame.draw->AddLine(ImVec2(at.x + list, at.y + header), ImVec2(at.x + list, at.y + size.y), Theme::palette.line);
	DrawList(frame, ImVec2(at.x, at.y + header), ImVec2(list, size.y - header));

	const ImVec2 page(at.x + list + padding, at.y + header + padding);
	const ImVec2 area(size.x - list - padding * 2.0f, size.y - header - padding * 2.0f);
	const std::vector<Graph>& graphs = frame.data.graphs;
	const auto graph = std::find_if(graphs.begin(), graphs.end(), [this](const Graph& one) { return one.id == page_; });
	if (graph != graphs.end()) DrawGraph(frame, page, area, *graph);
}

void Statistics::Panel::DrawHeader(Frame& frame, ImVec2 at, float width)
{
	const float header = Size::kHeader * frame.scale;
	const ImVec2 end(at.x + width, at.y + header);
	frame.draw->AddRectFilled(at, end, Theme::palette.header);
	Theme::TextAt(frame.draw, at.x + Size::kPadding * frame.scale, at.y + header * 0.5f, Theme::palette.accent, !IsPolls() ? Get(frame.texts, Text::Graphs) : frame.data.pollsTitle.empty() ? Get(frame.texts, Text::Polls) : frame.data.pollsTitle);
	if (Theme::HotArea(frame.draw, "close", ImVec2(end.x - header, at.y), end)) Close();
	Theme::Cross(frame.draw, ImVec2(end.x - header * 0.5f, at.y + header * 0.5f), header * 0.15f, frame.scale);
}

void Statistics::Panel::DrawList(Frame& frame, ImVec2 at, ImVec2 size)
{
	ImGui::SetCursorScreenPos(at);
	ImDrawList* const before = frame.draw;
	if (ImGui::BeginChild("list", size, ImGuiChildFlags_None, ImGuiWindowFlags_NoNav))
	{
		frame.draw = ImGui::GetWindowDrawList();
		const float row = Size::kRow * frame.scale;
		ImVec2 from = ImGui::GetCursorScreenPos();
		const auto entry = [&](uint32_t page, const std::string& name)
		{
			if (DrawEntry(frame, from, ImVec2(from.x + size.x, from.y + row), page, name)) page_ = page;
			from.y += row;
		};
		for (const Graph& graph : frame.data.graphs) entry(graph.id, graph.title);
		ImGui::SetCursorScreenPos(from);
		ImGui::Dummy(ImVec2(1.0f, 1.0f));
	}
	ImGui::EndChild();
	frame.draw = before;
}

bool Statistics::Panel::DrawEntry(Frame& frame, ImVec2 from, ImVec2 to, uint32_t page, const std::string& name)
{
	const bool isOpen = page == page_;
	if (isOpen) frame.draw->AddRectFilled(from, to, Theme::palette.open);
	ImGui::PushID(static_cast<int>(page));
	const bool isClicked = Theme::HotArea(frame.draw, "page", from, to);
	ImGui::PopID();
	const float margin = Size::kPadding * frame.scale;
	ClippedText(frame.draw, ImVec2(from.x + margin, from.y), ImVec2(to.x - margin, to.y), isOpen ? Theme::palette.strong : Theme::palette.text, name);
	return isClicked;
}

void Statistics::Panel::DrawPolls(Frame& frame, ImVec2 at, ImVec2 size)
{
	constexpr std::size_t kColumns = 2, kRows = (kPolls + kColumns - 1) / kColumns;
	const float gap = Size::kGap * frame.scale;
	const ImVec2 card((size.x - gap * (kColumns - 1)) / kColumns, (size.y - gap * (kRows - 1)) / kRows);
	for (std::size_t n = 0; n < kPolls; ++n)
	{
		const ImVec2 from(at.x + static_cast<float>(n / kRows) * (card.x + gap), at.y + static_cast<float>(n % kRows) * (card.y + gap));
		DrawPoll(frame, from, ImVec2(from.x + card.x, from.y + card.y), frame.data.polls[n]);
	}
}

void Statistics::Panel::DrawPoll(Frame& frame, ImVec2 from, ImVec2 to, const Poll& poll)
{
	const float scale = frame.scale, padding = Size::kPadding * scale;
	frame.draw->AddRectFilled(from, to, Theme::palette.card);
	const float left = from.x + padding, right = to.x - padding, title = from.y + 20.0f * scale;
	Theme::TextAt(frame.draw, left, title, Theme::palette.strong, poll.name);
	const float top = from.y + 38.0f * scale, bottom = top + 8.0f * scale;
	frame.draw->AddRectFilled(ImVec2(left, top), ImVec2(right, bottom), Theme::palette.line);
	if (poll.score)
	{
		const ImU32 colour = ColourOfScore(*poll.score);
		frame.draw->AddRectFilled(ImVec2(left, top), ImVec2(left + (right - left) * *poll.score, bottom), colour);
		TextRight(frame.draw, right, title, colour, Format(*poll.score * 100.0f, 1.0f, frame.style) + " %");
		const float change = poll.monthAgo ? (*poll.score - *poll.monthAgo) * 100.0f : 0.0f;
		if (std::fabs(change) >= 0.5f)
			TextRight(frame.draw, right - 62.0f * scale, title, Theme::palette.quiet, (change > 0.0f ? "+" : "") + Format(change, 1.0f, frame.style));
	}
	// Smaller until all of it fits.
	constexpr float kSmallest = 11.0f;
	const float room = right - left, height = to.y - bottom - 14.0f * scale;
	float text = Size::kSmallText;
	while (text > kSmallest && ImGui::GetFont()->CalcTextSizeA(text * scale, FLT_MAX, room, poll.advice.c_str()).y > height) text -= 0.5f;
	frame.draw->PushClipRect(from, to, true);
	frame.draw->AddText(nullptr, text * scale, ImVec2(left, bottom + 8.0f * scale), Theme::palette.quiet, poll.advice.c_str(), nullptr, room);
	frame.draw->PopClipRect();
}

std::vector<bool> Statistics::Panel::ShownPlots(const Graph& graph) const
{
	std::vector<bool> shown(graph.plots.size(), true);
	for (std::size_t n = 0; n < shown.size(); ++n)
	{
		const auto hidden = isHidden_.find({ graph.id, n });
		if (hidden != isHidden_.end() && hidden->second) shown[n] = false;
	}
	return shown;
}

void Statistics::Panel::DrawGraph(Frame& frame, ImVec2 at, ImVec2 size, const Graph& graph)
{
	// The values of another graph are still there for a moment after a click.
	const bool isRead = frame.data.graph == graph.id && frame.data.values.plots.size() == graph.plots.size();
	if (graph.hasBars)
	{
		if (isRead) DrawBars(frame, at, size, graph);
		return;
	}
	DrawPeriods(frame, at, size.x);
	if (!isRead || frame.data.values.moments.size() < 2) return;
	const float scale = frame.scale;
	const ImVec2 from(at.x + Size::kAxis * scale, at.y + (Size::kPeriods + Size::kGap * 1.5f) * scale);
	const float legend = (Size::kLegend + Size::kGap) * scale;
	const bool hasLegend = at.x + size.x - legend - from.x >= Size::kSmallestPlot * scale;
	const ImVec2 to(at.x + size.x - (hasLegend ? legend : 0.0f), at.y + size.y - Size::kMoments * scale);
	if (to.x <= from.x || to.y <= from.y) return;

	const Axis axis = AxisOf(graph, frame.data.values, ShownPlots(graph));
	std::optional<std::size_t> pointed;
	const ImVec2 mouse = ImGui::GetIO().MousePos;
	if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(from, to))
		pointed = static_cast<std::size_t>(std::lround((mouse.x - from.x) / (to.x - from.x) * static_cast<float>(frame.data.values.moments.size() - 1)));
	DrawLines(frame, from, to, graph, axis, pointed);
	if (hasLegend) DrawLegend(frame, ImVec2(to.x + Size::kGap * 2.0f * scale, from.y), ImVec2((Size::kLegend - Size::kGap) * scale, at.y + size.y - from.y), graph, axis, pointed);
}

void Statistics::Panel::DrawPeriods(Frame& frame, ImVec2 at, float width)
{
	const float each = width / static_cast<float>(std::max<std::size_t>(frame.data.periods.size(), 1)), height = Size::kPeriods * frame.scale;
	for (std::size_t n = 0; n < frame.data.periods.size(); ++n)
	{
		const ImVec2 from(at.x + each * static_cast<float>(n), at.y), to(from.x + each, at.y + height);
		const std::string& name = frame.data.periods[n];
		frame.draw->AddRectFilled(from, to, n == period_ ? Theme::palette.open : Theme::palette.card);
		ImGui::PushID(static_cast<int>(n));
		if (Theme::HotArea(frame.draw, "period", from, to)) period_ = n;
		ImGui::PopID();
		ClippedText(frame.draw, ImVec2(std::max(from.x + 4.0f * frame.scale, (from.x + to.x - WidthOf(name)) * 0.5f), from.y), to, n == period_ ? Theme::palette.strong : Theme::palette.text, name);
	}
}

void Statistics::Panel::DrawLines(Frame& frame, ImVec2 from, ImVec2 to, const Graph& graph, const Axis& axis, std::optional<std::size_t> pointed)
{
	const Values& values = frame.data.values;
	const float scale = frame.scale;
	const auto xOf = [&](std::size_t moment) { return from.x + (to.x - from.x) * static_cast<float>(moment) / static_cast<float>(values.moments.size() - 1); };
	const auto yOf = [&](float value) { return to.y - (to.y - from.y) * std::clamp((value - axis.lowest) / (axis.highest - axis.lowest), 0.0f, 1.0f); };

	ImGui::PushFont(nullptr, Size::kSmallText * scale);
	const int lines = static_cast<int>(std::floor((axis.highest - axis.lowest) / axis.step + 0.01f));
	for (int n = 0; n <= lines; ++n)
	{
		const float value = axis.lowest + axis.step * static_cast<float>(n);
		const float y = yOf(value);
		frame.draw->AddLine(ImVec2(from.x, y), ImVec2(to.x, y), Theme::palette.line);
		TextRight(frame.draw, from.x - 8.0f * scale, y, Theme::palette.quiet, Format(value, axis.step, frame.style));
	}
	constexpr std::size_t kMoments = 5;
	const float below = to.y + Size::kMoments * 0.6f * scale;
	if (!pointed)
		for (std::size_t n = 0; n < kMoments; ++n)
		{
			const std::size_t moment = (values.moments.size() - 1) * n / (kMoments - 1);
			const std::string name = NameOf(values.moments[moment]);
			const float width = WidthOf(name);
			Theme::TextAt(frame.draw, std::min(xOf(moment) - width * 0.5f, to.x - width), below, Theme::palette.quiet, name);
		}
	ImGui::PopFont();

	const std::vector<bool> shown = ShownPlots(graph);
	bool hasPoints = false;
	std::vector<ImVec2> points;
	for (std::size_t plot = 0; plot < graph.plots.size(); ++plot)
	{
		points.clear();
		for (std::size_t n = 0; n < values.plots[plot].size(); ++n)
			if (const std::optional<float>& value = values.plots[plot][n]) points.push_back(ImVec2(xOf(n), yOf(*value)));
		hasPoints = hasPoints || points.size() > 1;
		if (shown[plot]) frame.draw->AddPolyline(points.data(), static_cast<int>(points.size()), ColourOf(graph.plots[plot].colour), std::max(2.0f * scale, 1.0f));
	}
	if (!hasPoints) Theme::TextAt(frame.draw, from.x + Size::kPadding * scale, (from.y + to.y) * 0.5f, Theme::palette.quiet, Get(frame.texts, Text::NoHistory));

	if (!pointed) return;
	const float x = xOf(*pointed);
	const std::string name = NameOf(values.moments[*pointed]);
	frame.draw->AddLine(ImVec2(x, from.y), ImVec2(x, to.y), Theme::palette.accent);
	Theme::TextAt(frame.draw, std::clamp(x - WidthOf(name) * 0.5f, from.x, to.x - WidthOf(name)), below, Theme::palette.accent, name);
}

// The names with the values of the moment under the mouse, or else of today. A click hides a line.
void Statistics::Panel::DrawLegend(Frame& frame, ImVec2 at, ImVec2 size, const Graph& graph, const Axis& axis, std::optional<std::size_t> pointed)
{
	const float scale = frame.scale, row = Size::kLegendRow * scale;
	const std::vector<bool> shown = ShownPlots(graph);
	ImGui::SetCursorScreenPos(at);
	ImDrawList* const before = frame.draw;
	if (ImGui::BeginChild("legend", size, ImGuiChildFlags_None, ImGuiWindowFlags_NoNav))
	{
		frame.draw = ImGui::GetWindowDrawList();
		ImGui::PushFont(nullptr, Size::kSmallText * scale);
		ImVec2 from = ImGui::GetCursorScreenPos();
		const float right = from.x + size.x - 12.0f * scale;   // beside the scroll bar
		for (std::size_t n = 0; n < graph.plots.size(); ++n)
		{
			const Plot& plot = graph.plots[n];
			const std::vector<std::optional<float>>& values = frame.data.values.plots[n];
			const ImVec2 to(right, from.y + row);
			const float middle = from.y + row * 0.5f, half = 5.0f * scale;
			ImGui::PushID(static_cast<int>(n));
			if (Theme::HotArea(frame.draw, "line", from, to)) isHidden_[{ graph.id, n }] = shown[n];
			ImGui::PopID();
			const ImVec2 corner(from.x + 2.0f * scale, middle - half), end(corner.x + half * 2.0f, middle + half);
			if (shown[n]) frame.draw->AddRectFilled(corner, end, ColourOf(plot.colour));
			else frame.draw->AddRect(corner, end, Theme::palette.quiet);
			const std::optional<float> value = pointed && *pointed < values.size() ? values[*pointed] : LastOf(values);
			const std::string number = value ? Format(*value, axis.step >= 10.0f ? 1.0f : axis.step * 0.1f, frame.style) : "-";
			TextRight(frame.draw, right, middle, shown[n] ? Theme::palette.strong : Theme::palette.quiet, number);
			ClippedText(frame.draw, ImVec2(end.x + 6.0f * scale, from.y), ImVec2(right - WidthOf(number) - 6.0f * scale, to.y), shown[n] ? Theme::palette.text : Theme::palette.quiet, plot.name);
			from.y += row;
		}
		ImGui::SetCursorScreenPos(from);
		ImGui::Dummy(ImVec2(1.0f, 1.0f));
		ImGui::PopFont();
	}
	ImGui::EndChild();
	frame.draw = before;
}

void Statistics::Panel::DrawBars(Frame& frame, ImVec2 at, ImVec2 size, const Graph& graph)
{
	if (graph.plots.empty()) return;
	const float scale = frame.scale;
	const Axis axis = AxisOf(graph, frame.data.values, {});
	const float row = std::min(size.y / static_cast<float>(graph.plots.size()), Size::kTallestBar * 1.4f * scale);
	const float left = at.x + Size::kBarName * scale, right = at.x + size.x - Size::kBarValue * scale;
	const auto xOf = [&](const Plot& plot, float value) { return left + (right - left) * LengthOf(plot, axis, value); };
	for (std::size_t n = 0; n < graph.plots.size(); ++n)
	{
		const Plot& plot = graph.plots[n];
		const float top = at.y + row * static_cast<float>(n), middle = top + row * 0.5f, half = row * 0.32f;
		ClippedText(frame.draw, ImVec2(at.x, top), ImVec2(left - 10.0f * scale, top + row), Theme::palette.text, plot.name);
		frame.draw->AddRectFilled(ImVec2(left, middle - half), ImVec2(right, middle + half), Theme::palette.card);
		const std::optional<float> value = LastOf(frame.data.values.plots[n]);
		if (!value) continue;
		const float zero = xOf(plot, 0.0f), end = xOf(plot, *value);
		frame.draw->AddRectFilled(ImVec2(std::min(zero, end), middle - half), ImVec2(std::max(zero, end), middle + half), ColourOf(plot.colour));
		TextRight(frame.draw, at.x + size.x, middle, Theme::palette.strong, Format(*value, axis.step >= 10.0f ? 1.0f : axis.step * 0.1f, frame.style));
	}
}
