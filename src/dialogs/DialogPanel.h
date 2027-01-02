// Draws a dialog of the game with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "dialogs/DialogModel.h"
#include "icons/IconSet.h"
#include "imgui.h"

#include <array>
#include <functional>

namespace Dialogs
{
	// The picture of a control, with its size in pixels of the original. Null while there is none.
	struct Picture
	{
		ImTextureID texture{};
		float width = 0.0f;
		float height = 0.0f;
	};
	using PictureOf = std::function<Picture(uint64_t control)>;

	class Panel
	{
	public:
		// The window stays between `top` and `bottom`, as far as it still covers the original. `isBehind`: another dialog waits for the player.
		Action Draw(const Dialog& dialog, const PictureOf& pictureOf, const IconSet& icons, float scale, float top, float bottom, bool isBehind = false);
		// The dialog closed. The next one can have the same address.
		void Reset() { dialog_ = writing_ = 0; }

	private:
		struct Frame;

		void FillGround(Frame& frame, const std::vector<Area>& ground, ImVec2 at, ImVec2 end, int32_t bottom, ImU32 colour);
		void Move(Frame& frame, ImVec2 at, ImVec2 size, float top, float bottom);
		void DrawText(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawEdit(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawButton(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawIcon(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawCheck(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawSlider(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawPicture(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);
		void DrawCanvas(Frame& frame, const Control& control, ImVec2 from, ImVec2 to);

		bool isHeld_ = false;             // the player moves the window
		uint64_t dialog_ = 0;             // the one of the last frame
		uint64_t writing_ = 0;            // the field that the player writes in
		std::array<char, 256> text_{};    // what it has now
		ImVec2 mouse_;                    // on the canvas that the player pressed
	};
}
