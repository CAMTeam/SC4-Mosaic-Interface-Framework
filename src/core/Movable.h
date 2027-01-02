// Lets the player move a window of MOSAIC by its title.
#pragma once
#include "imgui.h"

#include <algorithm>

class Movable
{
public:
	// Where the window goes. `at`: its place in the layout of the theme. All of it stays on the screen.
	ImVec2 Place(ImVec2 at, ImVec2 size)
	{
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		const ImVec2 place(std::clamp(at.x + moved_.x, 0.0f, std::max(screen.x - size.x, 0.0f)), std::clamp(at.y + moved_.y, 0.0f, std::max(screen.y - size.y, 0.0f)));
		// A window that was not moved may stand out of a small screen, as the theme wants it.
		if (moved_.x == 0.0f && moved_.y == 0.0f) return at;
		moved_ = ImVec2(place.x - at.x, place.y - at.y);
		return place;
	}

	// Call at the end of the window. `title`: the height of the part that it can be held by, below its upper edge.
	void Follow(float title)
	{
		const ImVec2 at = ImGui::GetWindowPos(), mouse = ImGui::GetIO().MousePos;
		const bool isOnTitle = mouse.y >= at.y && mouse.y < at.y + title && ImGui::IsWindowHovered();
		if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) isHeld_ = false;
		else if (isOnTitle && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered()) isHeld_ = true;
		if (!isHeld_) return;
		moved_.x += ImGui::GetIO().MouseDelta.x;
		moved_.y += ImGui::GetIO().MouseDelta.y;
	}

private:
	ImVec2 moved_;          // from its place in the layout
	bool isHeld_ = false;
};
