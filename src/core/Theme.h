// The colours and drawing helpers that MOSAIC's windows share.
#pragma once
#include "imgui.h"

#include <algorithm>
#include <string>

namespace Theme
{
	// Every colour of the windows, and what a theme can change (ThemeFile.h). Only the pictures and colours that come from the
	// game, the zones and the coloured parts of the icons have their own.
	// The last number is how solid a colour is: 255 lets nothing through.
	struct Palette
	{
		ImU32 panel = IM_COL32(18, 19, 22, 232);          // the ground of a window or a bar
		ImU32 status = IM_COL32(12, 13, 15, 236);         // the ground of the bar at the bottom and of its labels
		ImU32 header = IM_COL32(34, 36, 42, 244);         // the title of a window, and tips
		ImU32 card = IM_COL32(255, 255, 255, 12);         // a button, a field or a row in a window
		ImU32 folder = IM_COL32(104, 196, 236, 34);       // a card that opens more cards
		ImU32 edge = IM_COL32(96, 98, 106, 120);          // around a window or a button
		ImU32 line = IM_COL32(255, 255, 255, 36);         // between two rows, and the ground of a bar or slider
		ImU32 strong = IM_COL32(255, 255, 255, 255);      // titles and values
		ImU32 text = IM_COL32(206, 208, 214, 255);
		ImU32 quiet = IM_COL32(150, 153, 161, 255);       // notes, and what cannot be used
		ImU32 accent = IM_COL32(104, 196, 236, 255);      // what is chosen or can be moved
		ImU32 hover = IM_COL32(255, 255, 255, 40);        // over the thing below the mouse
		ImU32 open = IM_COL32(104, 196, 236, 70);         // a button that is down or has its menu open
		ImU32 icon = IM_COL32(232, 234, 240, 255);        // the light parts of the icons
		ImU32 good = IM_COL32(112, 214, 130, 255);        // income, and values that rise
		ImU32 bad = IM_COL32(255, 138, 124, 255);         // expenses, debts and problems
		ImU32 scores[3] = { IM_COL32(232, 92, 79, 255), IM_COL32(237, 199, 87, 255), IM_COL32(112, 209, 125, 255) };   // of a poll: low, middle, high
		ImU32 demands[3] = { IM_COL32(96, 200, 84, 255), IM_COL32(92, 148, 240, 255), IM_COL32(232, 200, 64, 255) };   // R, C and I
		ImU32 ages[4] = { IM_COL32(64, 146, 208, 255), IM_COL32(150, 200, 232, 255), IM_COL32(96, 186, 74, 255), IM_COL32(172, 184, 74, 255) };   // from young to old
	};
	inline Palette palette;   // the one in use

	constexpr ImU32 kNothing = IM_COL32(0, 0, 0, 0);
	// Over a picture: as it is, and faded because it cannot be used.
	constexpr ImU32 kWholePicture = IM_COL32(255, 255, 255, 255);
	constexpr ImU32 kFadedPicture = IM_COL32(255, 255, 255, 90);

	constexpr ImU32 kOnMap = IM_COL32(255, 255, 255, 255);   // over the picture of the city, which no theme changes

	// For a window over one of the original, which must not be seen.
	constexpr ImU32 Opaque(ImU32 colour) { return colour | IM_COL32_A_MASK; }
	constexpr ImU32 WithAlpha(ImU32 colour, ImU32 alpha) { return (colour & ~IM_COL32_A_MASK) | alpha << IM_COL32_A_SHIFT; }

	// A ground that needs dark texts.
	constexpr bool IsLight(ImU32 ground)
	{
		return (ground >> IM_COL32_R_SHIFT & 0xFF) * 3 + (ground >> IM_COL32_G_SHIFT & 0xFF) * 6 + (ground >> IM_COL32_B_SHIFT & 0xFF) > 1275;   // half of 2550
	}

	// Text with its middle at `middle`: the line height is not the height of the letters.
	inline void TextAt(ImDrawList* draw, float x, float middle, ImU32 colour, const std::string& text)
	{
		draw->AddText(ImVec2(x, middle - ImGui::GetTextLineHeight() * 0.5f), colour, text.c_str());
	}

	// A colour of the files in icons/. The light parts have to be seen on the ground of the theme, and the dark details on them.
	constexpr ImU32 IconColour(const Palette& colours, ImU32 colour)
	{
		constexpr ImU32 kLightPart = IM_COL32(0xE8, 0xEA, 0xF0, 0), kDetails[] = { IM_COL32(0x3A, 0x3E, 0x48, 0), IM_COL32(0x30, 0x33, 0x38, 0) };
		const ImU32 solidity = colour & IM_COL32_A_MASK, plain = colour & ~IM_COL32_A_MASK;
		if (plain == kLightPart) return solidity | (colours.icon & ~IM_COL32_A_MASK);
		if ((plain == kDetails[0] || plain == kDetails[1]) && !IsLight(colours.icon)) return solidity | kLightPart;
		return colour;
	}

	// A text on a colour that a theme or a plugin has chosen.
	constexpr ImU32 TextOn(ImU32 ground) { return IsLight(ground) ? IM_COL32(16, 20, 30, 255) : IM_COL32(255, 255, 255, 255); }

	// What ImGui draws itself, such as text fields and scroll bars, for as long as the object lives. Its own colours belong to
	// every plugin of the player.
	class ImGuiColours
	{
	public:
		ImGuiColours()
		{
			ImGui::PushStyleColor(ImGuiCol_Text, palette.strong);
			ImGui::PushStyleColor(ImGuiCol_TextDisabled, palette.quiet);
			ImGui::PushStyleColor(ImGuiCol_InputTextCursor, palette.strong);
			ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, palette.open);
			ImGui::PushStyleColor(ImGuiCol_FrameBg, palette.card);
			ImGui::PushStyleColor(ImGuiCol_Border, palette.edge);
			ImGui::PushStyleColor(ImGuiCol_ChildBg, kNothing);
			ImGui::PushStyleColor(ImGuiCol_PopupBg, palette.header);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, kNothing);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, palette.edge);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, palette.quiet);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, palette.accent);
		}
		~ImGuiColours() { ImGui::PopStyleColor(12); }
		ImGuiColours(const ImGuiColours&) = delete;
		ImGuiColours& operator=(const ImGuiColours&) = delete;
	};

	// A tip beside the mouse. The one of ImGui would have the colours of other plugins.
	inline void Tip(const std::string& text, float padding, float width)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padding, padding));
		const ImGuiColours colours;
		if (ImGui::BeginTooltip())
		{
			ImGui::PushTextWrapPos(width);
			ImGui::TextUnformatted(text.c_str());
			ImGui::PopTextWrapPos();
			ImGui::EndTooltip();
		}
		ImGui::PopStyleVar();
	}

	// For a text that is cut off: the tip shows all of it.
	inline void WholeTextTip(const std::string& text) { Tip(text, ImGui::GetFontSize() * 0.5f, ImGui::GetFontSize() * 22.0f); }

	// An invisible button that lights up under the mouse.
	inline bool HotArea(ImDrawList* draw, const char* id, ImVec2 from, ImVec2 to)
	{
		ImGui::SetCursorScreenPos(from);
		const bool clicked = ImGui::InvisibleButton(id, ImVec2(to.x - from.x, to.y - from.y));
		if (ImGui::IsItemHovered()) draw->AddRectFilled(from, to, palette.hover);
		return clicked;
	}

	// Points to the right.
	inline void Chevron(ImDrawList* draw, ImVec2 centre, float half, float scale)
	{
		const ImVec2 points[] = { ImVec2(centre.x - half * 0.5f, centre.y - half), ImVec2(centre.x + half * 0.5f, centre.y),
			ImVec2(centre.x - half * 0.5f, centre.y + half) };
		draw->AddPolyline(points, 3, palette.accent, std::max(1.6f * scale, 1.0f));
	}

	inline void Cross(ImDrawList* draw, ImVec2 centre, float half, float scale)
	{
		const float thickness = std::max(2.0f * scale, 1.0f);
		draw->AddLine(ImVec2(centre.x - half, centre.y - half), ImVec2(centre.x + half, centre.y + half), palette.strong, thickness);
		draw->AddLine(ImVec2(centre.x - half, centre.y + half), ImVec2(centre.x + half, centre.y - half), palette.strong, thickness);
	}
}
