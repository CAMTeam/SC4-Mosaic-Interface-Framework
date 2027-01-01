#include "dataviews/DataViewPanel.h"
#include "core/Theme.h"

#include <algorithm>

namespace
{
	using namespace DataViews;
	using City::Get;
	using City::Text;

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 300.0f;
		constexpr float kTop = 48.0f;
		constexpr float kRight = 16.0f;
		constexpr float kHeader = 40.0f;
		constexpr float kRow = 25.0f;
		constexpr float kPadding = 14.0f;
		constexpr float kText = 17.0f;
		constexpr float kSmallText = 14.0f;
		constexpr float kLegendRow = 20.0f;
		constexpr float kFooter = 30.0f;
		constexpr float kSwatch = 26.0f;
	}

	constexpr Group kFolders[] = { Group::Traffic, Group::Desirability };

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

	void ClippedText(ImDrawList* draw, ImVec2 from, ImVec2 to, ImU32 colour, const std::string& text)
	{
		draw->PushClipRect(from, to, true);
		Theme::TextAt(draw, from.x, (from.y + to.y) * 0.5f, colour, text);
		draw->PopClipRect();
		if (from.x + ImGui::CalcTextSize(text.c_str()).x > to.x && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(from, to)) Theme::WholeTextTip(text);
	}

	float LegendHeight(const DataView& view) { return view.legend.empty() ? 0.0f : static_cast<float>(view.legend.size()) * Size::kLegendRow + Size::kPadding * 2.0f; }
}

// At scale 1, with the folders as they are now.
float DataViews::Panel::ListHeight(const Data& data) const
{
	std::size_t rows = 1 + std::size(kFolders);
	for (const DataView& view : data.views)
	{
		const Group group = GroupOf(view.mode);
		if (group == Group::General || openFolders_.contains(group)) ++rows;
	}
	return static_cast<float>(rows) * Size::kRow;
}

bool DataViews::Panel::Draw(const Data& data, const City::Texts& texts, bool isMapOpen, float bottom, float scale)
{
	if (!open_) return false;
	bool isMapClicked = false;
	const auto chosen = std::find_if(data.views.begin(), data.views.end(), [this](const DataView& view) { return view.mode == mode_; });
	const float legend = chosen != data.views.end() ? LegendHeight(*chosen) * scale : 0.0f;
	const float footer = Size::kFooter * scale;
	const float header = Size::kHeader * scale, top = Size::kTop * scale, width = Size::kWidth * scale;
	const float list = std::max(std::min(ListHeight(data) * scale, bottom - top - header - legend - footer), Size::kRow * 3.0f * scale);
	const ImVec2 at(ImGui::GetIO().DisplaySize.x - width - Size::kRight * scale, top);
	const ImVec2 size(width, header + list + legend + footer);

	ImGui::PushFont(nullptr, Size::kText * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 0.0f);
	ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, Theme::kNothing);
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, Theme::palette.edge);
	ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::kNothing);
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin("##SC4MosaicDataViews", nullptr, kWindowFlags))
	{
		Frame frame{ data, texts, scale, ImGui::GetWindowDrawList() };
		const ImVec2 end(at.x + size.x, at.y + size.y);
		frame.draw->AddRectFilled(at, end, Theme::palette.panel);
		DrawHeader(frame, at, size.x);
		frame.draw->AddRect(at, end, Theme::palette.edge);
		DrawList(frame, ImVec2(at.x, at.y + header), ImVec2(size.x, list));
		if (legend > 0.0f) DrawLegend(frame, ImVec2(at.x, end.y - footer - legend), size.x, *chosen);
		const ImVec2 corner(at.x, end.y - footer);
		frame.draw->AddRectFilled(corner, end, isMapOpen ? Theme::palette.open : Theme::palette.card);
		isMapClicked = Theme::HotArea(frame.draw, "map", corner, end);
		Theme::TextAt(frame.draw, at.x + Size::kPadding * scale, end.y - footer * 0.5f, Theme::palette.strong, Get(texts, Text::Map));
		frame.draw->AddRect(at, end, Theme::palette.edge);
	}
	ImGui::End();
	ImGui::PopStyleColor(3);
	ImGui::PopStyleVar(5);
	ImGui::PopFont();
	return isMapClicked;
}

void DataViews::Panel::DrawHeader(Frame& frame, ImVec2 at, float width)
{
	const float header = Size::kHeader * frame.scale;
	const ImVec2 end(at.x + width, at.y + header);
	frame.draw->AddRectFilled(at, end, Theme::palette.header);
	Theme::TextAt(frame.draw, at.x + Size::kPadding * frame.scale, at.y + header * 0.5f, Theme::palette.accent, Get(frame.texts, Text::DataViews));
	if (Theme::HotArea(frame.draw, "close", ImVec2(end.x - header, at.y), end)) Close();
	Theme::Cross(frame.draw, ImVec2(end.x - header * 0.5f, at.y + header * 0.5f), header * 0.15f, frame.scale);
}

void DataViews::Panel::DrawList(Frame& frame, ImVec2 at, ImVec2 size)
{
	ImGui::SetCursorScreenPos(at);
	ImDrawList* const before = frame.draw;
	if (ImGui::BeginChild("list", size, ImGuiChildFlags_None, ImGuiWindowFlags_NoNav))
	{
		frame.draw = ImGui::GetWindowDrawList();
		const float row = Size::kRow * frame.scale;
		ImVec2 from = ImGui::GetCursorScreenPos();
		const auto next = [&] { const ImVec2 start = from; from.y += row; return start; };
		const auto endOf = [&](ImVec2 start) { return ImVec2(start.x + size.x, start.y + row); };
		const auto draw = [&](Group group, float indent)
		{
			for (const DataView& view : frame.data.views)
			{
				if (GroupOf(view.mode) != group) continue;
				const ImVec2 start = next();
				DrawView(frame, start, endOf(start), view.mode, view.name, indent);
			}
		};
		const ImVec2 first = next();
		DrawView(frame, first, endOf(first), 0, frame.data.off, 0.0f);
		draw(Group::General, 0.0f);
		for (const Group group : kFolders)
		{
			const ImVec2 start = next();
			const bool isOpen = openFolders_.contains(group);
			DrawFolder(frame, start, endOf(start), group);
			if (isOpen) draw(group, Size::kPadding * frame.scale);
		}
		ImGui::SetCursorScreenPos(ImVec2(from.x, from.y - 1.0f));   // tells ImGui where the list ends
		ImGui::Dummy(ImVec2(1.0f, 1.0f));
	}
	ImGui::EndChild();
	frame.draw = before;
}

void DataViews::Panel::DrawView(Frame& frame, ImVec2 from, ImVec2 to, uint32_t mode, const std::string& name, float indent)
{
	const bool isChosen = mode == mode_;
	if (isChosen) frame.draw->AddRectFilled(from, to, Theme::palette.open);
	ImGui::PushID(static_cast<int>(mode));
	// A second click turns it off.
	if (Theme::HotArea(frame.draw, "view", from, to)) mode_ = isChosen ? 0 : mode;
	ImGui::PopID();
	const float margin = Size::kPadding * frame.scale;
	ClippedText(frame.draw, ImVec2(from.x + margin + indent, from.y), ImVec2(to.x - margin, to.y), isChosen ? Theme::palette.strong : Theme::palette.text, name);
}

void DataViews::Panel::DrawFolder(Frame& frame, ImVec2 from, ImVec2 to, Group group)
{
	const bool isOpen = openFolders_.contains(group);
	frame.draw->AddRectFilled(from, to, Theme::palette.folder);
	ImGui::PushID(static_cast<int>(group));
	if (Theme::HotArea(frame.draw, "folder", from, to))
	{
		if (isOpen) openFolders_.erase(group);
		else openFolders_.insert(group);
	}
	ImGui::PopID();
	const float margin = Size::kPadding * frame.scale, middle = (from.y + to.y) * 0.5f;
	ClippedText(frame.draw, ImVec2(from.x + margin, from.y), ImVec2(to.x - margin * 2.0f, to.y), Theme::palette.strong, group == Group::Traffic ? frame.data.traffic : frame.data.desirability);
	if (!isOpen) Theme::Chevron(frame.draw, ImVec2(to.x - margin * 1.5f, middle), 4.5f * frame.scale, frame.scale);
}

void DataViews::Panel::DrawLegend(Frame& frame, ImVec2 at, float width, const DataView& view)
{
	const float scale = frame.scale, padding = Size::kPadding * scale, row = Size::kLegendRow * scale;
	frame.draw->AddLine(at, ImVec2(at.x + width, at.y), Theme::palette.line);
	ImGui::PushFont(nullptr, Size::kSmallText * scale);
	float y = at.y + padding;
	for (const LegendRow& line : view.legend)
	{
		const ImVec2 from(at.x + padding, y), to(from.x + Size::kSwatch * scale, y + row);
		frame.draw->AddRectFilled(from, to, IM_COL32(line.colour >> 16 & 0xFF, line.colour >> 8 & 0xFF, line.colour & 0xFF, 255));
		ClippedText(frame.draw, ImVec2(to.x + 10.0f * scale, y), ImVec2(at.x + width - padding, to.y), Theme::palette.text, line.text);
		y += row;
	}
	ImGui::PopFont();
}
