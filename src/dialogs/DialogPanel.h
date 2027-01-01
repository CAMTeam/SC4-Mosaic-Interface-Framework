// Draws a dialog of the game with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "dialogs/DialogModel.h"
#include "imgui.h"

#include <array>
#include <functional>

namespace Dialogs
{
	// The picture of a control. Null while there is none.
	using PictureOf = std::function<ImTextureID(uint64_t control)>;

	class Panel
	{
	public:
		Action Draw(const Dialog& dialog, const PictureOf& pictureOf, float scale);

	private:
		struct Frame;

		void DrawText(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawEdit(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawButton(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawCheck(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawSlider(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawPicture(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);

		uint64_t dialog_ = 0;             // the one of the last frame
		uint64_t writing_ = 0;            // the field that the player writes in
		std::array<char, 256> text_{};    // what it has now
	};
}
