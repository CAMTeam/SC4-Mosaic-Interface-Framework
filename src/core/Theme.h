// The colours and drawing helpers that MOSAIC's windows share.
#pragma once
#include "imgui.h"

#include <algorithm>
#include <string>

namespace Theme
{
	constexpr ImU32 kPanel = IM_COL32(18, 19, 22, 232);
	constexpr ImU32 kHeader = IM_COL32(34, 36, 42, 244);
	constexpr ImU32 kCard = IM_COL32(255, 255, 255, 12);
	constexpr ImU32 kFolder = IM_COL32(104, 196, 236, 34);   // a card that opens more cards
	constexpr ImU32 kEdge = IM_COL32(96, 98, 106, 120);
	constexpr ImU32 kLine = IM_COL32(255, 255, 255, 36);
	constexpr ImU32 kStrong = IM_COL32(255, 255, 255, 255);
	constexpr ImU32 kText = IM_COL32(206, 208, 214, 255);
	constexpr ImU32 kQuiet = IM_COL32(150, 153, 161, 255);
	constexpr ImU32 kAccent = IM_COL32(104, 196, 236, 255);
	constexpr ImU32 kHover = IM_COL32(255, 255, 255, 40);
	constexpr ImU32 kOpen = IM_COL32(104, 196, 236, 70);

	// Text with its middle at `middle`: the line height is not the height of the letters.
	inline void TextAt(ImDrawList* draw, float x, float middle, ImU32 colour, const std::string& text)
	{
		draw->AddText(ImVec2(x, middle - ImGui::GetTextLineHeight() * 0.5f), colour, text.c_str());
	}

	// An invisible button that lights up under the mouse.
	inline bool HotArea(ImDrawList* draw, const char* id, ImVec2 from, ImVec2 to)
	{
		ImGui::SetCursorScreenPos(from);
		const bool clicked = ImGui::InvisibleButton(id, ImVec2(to.x - from.x, to.y - from.y));
		if (ImGui::IsItemHovered()) draw->AddRectFilled(from, to, kHover);
		return clicked;
	}

	// Points to the right.
	inline void Chevron(ImDrawList* draw, ImVec2 centre, float half, float scale)
	{
		const ImVec2 points[] = { ImVec2(centre.x - half * 0.5f, centre.y - half), ImVec2(centre.x + half * 0.5f, centre.y),
			ImVec2(centre.x - half * 0.5f, centre.y + half) };
		draw->AddPolyline(points, 3, kAccent, std::max(1.6f * scale, 1.0f));
	}

	inline void Cross(ImDrawList* draw, ImVec2 centre, float half, float scale)
	{
		const float thickness = std::max(2.0f * scale, 1.0f);
		draw->AddLine(ImVec2(centre.x - half, centre.y - half), ImVec2(centre.x + half, centre.y + half), kStrong, thickness);
		draw->AddLine(ImVec2(centre.x - half, centre.y + half), ImVec2(centre.x + half, centre.y - half), kStrong, thickness);
	}
}
