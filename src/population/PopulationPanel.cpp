// The panel is drawn by hand on an empty ImGui window. ImGui has one style for every plugin of the player: nothing here
// changes it for good, every push has its pop.

#include "population/PopulationPanel.h"

#include "imgui.h"

#include <algorithm>

namespace
{
	using namespace Population;

	namespace Colour
	{
		constexpr ImU32 kPanel = IM_COL32(18, 19, 22, 214);
		constexpr ImU32 kHeader = IM_COL32(34, 36, 42, 240);
		constexpr ImU32 kEdge = IM_COL32(96, 98, 106, 120);
		constexpr ImU32 kLine = IM_COL32(255, 255, 255, 28);
		constexpr ImU32 kTitle = IM_COL32(104, 196, 236, 255);
		constexpr ImU32 kStrong = IM_COL32(255, 255, 255, 255);
		constexpr ImU32 kText = IM_COL32(206, 208, 214, 255);
		constexpr ImU32 kGood = IM_COL32(112, 214, 130, 255);
		constexpr ImU32 kBad = IM_COL32(255, 138, 124, 255);
		constexpr ImU32 kHover = IM_COL32(255, 255, 255, 40);
		constexpr ImU32 kAges[] = {
			IM_COL32(64, 146, 208, 255), IM_COL32(150, 200, 232, 255), IM_COL32(96, 186, 74, 255), IM_COL32(172, 184, 74, 255)
		};
	}

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 380.0f;
		constexpr float kPadding = 16.0f;
		constexpr float kHeader = 40.0f;
		constexpr float kRow = 24.0f;
		constexpr float kGap = 12.0f;
		constexpr float kText = 17.0f;
		constexpr float kChart = 116.0f;
		constexpr float kRing = 24.0f;
		constexpr float kSwatch = 14.0f;
		constexpr float kOpenButton = 44.0f;
		constexpr float kLeft = 16.0f;
		constexpr float kTop = 48.0f;
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus;

	constexpr float kPi = 3.14159265f;

	ImU32 ToneColour(Tone tone)
	{
		switch (tone)
		{
		case Tone::Strong: return Colour::kStrong;
		case Tone::Good: return Colour::kGood;
		case Tone::Bad: return Colour::kBad;
		default: return Colour::kText;
		}
	}

	// Text with its middle at `middle`: the line height is not the height of the letters.
	void TextAt(ImDrawList* draw, float x, float middle, ImU32 colour, const std::string& text)
	{
		draw->AddText(ImVec2(x, middle - ImGui::GetTextLineHeight() * 0.5f), colour, text.c_str());
	}

	void TextRight(ImDrawList* draw, float right, float middle, ImU32 colour, const std::string& text)
	{
		TextAt(draw, right - ImGui::CalcTextSize(text.c_str()).x, middle, colour, text);
	}

	void DrawPeopleIcon(ImDrawList* draw, ImVec2 centre, float size, ImU32 colour)
	{
		draw->AddCircleFilled(ImVec2(centre.x, centre.y - size * 0.20f), size * 0.20f, colour);
		draw->PathArcTo(ImVec2(centre.x, centre.y + size * 0.42f), size * 0.36f, kPi, kPi * 2.0f);
		draw->PathFillConvex(colour);
	}

	void DrawCross(ImDrawList* draw, ImVec2 centre, float half, float thickness, ImU32 colour)
	{
		draw->AddLine(ImVec2(centre.x - half, centre.y - half), ImVec2(centre.x + half, centre.y + half), colour, thickness);
		draw->AddLine(ImVec2(centre.x - half, centre.y + half), ImVec2(centre.x + half, centre.y - half), colour, thickness);
	}

	void DrawRing(ImDrawList* draw, ImVec2 centre, float radius, float thickness, const std::vector<AgeShare>& ages)
	{
		constexpr int kSegments = 96;
		constexpr float kSpace = 0.025f;   // radians between two parts
		float start = -kPi * 0.5f;
		for (std::size_t n = 0; n < ages.size(); ++n)
		{
			const float sweep = static_cast<float>(ages[n].share) * kPi * 2.0f;
			if (sweep > kSpace * 2.0f)
			{
				draw->PathArcTo(centre, radius, start + kSpace * 0.5f, start + sweep - kSpace * 0.5f, kSegments);
				draw->PathStroke(Colour::kAges[n], thickness);
			}
			start += sweep;
		}
	}

	float DrawAges(ImDrawList* draw, const View& view, const Texts& texts, float left, float right, float top, float scale)
	{
		const float row = Size::kRow * scale;
		TextAt(draw, left, top + row * 0.5f, Colour::kStrong, Get(texts, Text::AgeDistribution));
		top += row + Size::kGap * 0.5f * scale;

		if (view.ages.empty())
		{
			TextAt(draw, left, top + row * 0.5f, Colour::kText, Get(texts, Text::NoAges));
			return top + row;
		}

		const float chart = Size::kChart * scale;
		const float ring = Size::kRing * scale;
		DrawRing(draw, ImVec2(left + chart * 0.5f, top + chart * 0.5f), (chart - ring) * 0.5f, ring, view.ages);

		const float swatch = Size::kSwatch * scale;
		const float legend = left + chart + Size::kPadding * scale;
		float middle = top + chart * 0.5f - row * (static_cast<float>(view.ages.size()) - 1.0f) * 0.5f;
		for (std::size_t n = 0; n < view.ages.size(); ++n)
		{
			draw->AddRectFilled(ImVec2(legend, middle - swatch * 0.5f), ImVec2(legend + swatch, middle + swatch * 0.5f), Colour::kAges[n]);
			TextAt(draw, legend + swatch * 1.6f, middle, Colour::kText, Get(texts, view.ages[n].label));
			TextRight(draw, right, middle, Colour::kText, view.ages[n].percent);
			middle += row;
		}
		return top + chart;
	}

	float PanelHeight(const View& view, float scale)
	{
		const float rows = Size::kRow * static_cast<float>(view.rows.size());
		const float ages = Size::kRow + Size::kGap * 0.5f + (view.ages.empty() ? Size::kRow : Size::kChart);
		return (Size::kHeader + Size::kGap + rows + Size::kGap * 2.0f + ages + Size::kGap) * scale;
	}
}

void Population::Panel::Draw(const View& view, const Texts& texts, float scale, bool ownButton)
{
	if (!open_ && !ownButton) return;
	ImGui::PushFont(nullptr, Size::kText * scale);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
	if (open_) DrawWindow(view, texts, scale);
	else DrawOpenButton(scale);
	ImGui::PopStyleVar(3);
	ImGui::PopFont();
}

void Population::Panel::DrawOpenButton(float scale)
{
	const float size = Size::kOpenButton * scale;
	ImGui::SetNextWindowPos(ImVec2(Size::kLeft * scale, Size::kTop * scale), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(size, size));
	if (ImGui::Begin("##SC4MosaicPopulationButton", nullptr, kWindowFlags | ImGuiWindowFlags_NoMove))
	{
		const ImVec2 at = ImGui::GetWindowPos();
		const ImVec2 end(at.x + size, at.y + size);
		if (ImGui::InvisibleButton("open", ImVec2(size, size))) open_ = true;
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		draw->AddRectFilled(at, end, Colour::kPanel);
		if (ImGui::IsItemHovered()) draw->AddRectFilled(at, end, Colour::kHover);
		draw->AddRect(at, end, Colour::kEdge);
		DrawPeopleIcon(draw, ImVec2(at.x + size * 0.5f, at.y + size * 0.5f), size * 0.8f, Colour::kTitle);
	}
	ImGui::End();
}

void Population::Panel::DrawWindow(const View& view, const Texts& texts, float scale)
{
	const ImVec2 size(Size::kWidth * scale, PanelHeight(view, scale));
	const float header = Size::kHeader * scale;
	ImGui::SetNextWindowPos(ImVec2(Size::kLeft * scale, Size::kTop * scale), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin("##SC4MosaicPopulation", nullptr, kWindowFlags))
	{
		const ImVec2 at = ImGui::GetWindowPos();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		const float left = at.x + Size::kPadding * scale;
		const float right = end.x - Size::kPadding * scale;
		const float middle = at.y + header * 0.5f;
		ImDrawList* const draw = ImGui::GetWindowDrawList();

		draw->AddRectFilled(at, end, Colour::kPanel);
		draw->AddRectFilled(at, ImVec2(end.x, at.y + header), Colour::kHeader);
		draw->AddRect(at, end, Colour::kEdge);
		DrawPeopleIcon(draw, ImVec2(left + header * 0.25f, middle), header * 0.7f, Colour::kText);
		const std::string& title = Get(texts, Text::Title);
		TextAt(draw, at.x + (size.x - ImGui::CalcTextSize(title.c_str()).x) * 0.5f, middle, Colour::kTitle, title);

		ImGui::SetCursorScreenPos(ImVec2(end.x - header, at.y));
		if (ImGui::InvisibleButton("close", ImVec2(header, header))) open_ = false;
		if (ImGui::IsItemHovered()) draw->AddRectFilled(ImVec2(end.x - header, at.y), ImVec2(end.x, at.y + header), Colour::kHover);
		DrawCross(draw, ImVec2(end.x - header * 0.5f, middle), header * 0.16f, std::max(2.0f * scale, 1.0f), Colour::kStrong);

		const float row = Size::kRow * scale;
		float y = at.y + header + Size::kGap * scale;
		for (const Row& item : view.rows)
		{
			const bool strong = item.tone == Tone::Strong;
			TextAt(draw, left, y + row * 0.5f, strong ? Colour::kStrong : Colour::kText, Get(texts, item.label));
			TextRight(draw, right, y + row * 0.5f, ToneColour(item.tone), item.value);
			y += row;
		}
		y += Size::kGap * scale;
		draw->AddLine(ImVec2(at.x, y), ImVec2(end.x, y), Colour::kLine);
		DrawAges(draw, view, texts, left, right, y + Size::kGap * scale, scale);
	}
	ImGui::End();
}
