// Draws the city interface with ImGui: the toolbar and the bar under it. It knows nothing of the game:
// tests/preview.cpp draws it without one.
#pragma once
#include "city/StatusModel.h"
#include "city/Tools.h"
#include "icons/IconSet.h"

namespace City
{
	// What the player clicked in this frame.
	struct Click
	{
		Action action;
		bool population = false;
	};

	class Bar
	{
	public:
		explicit Bar(const IconSet& icons) : icons_(icons) {}

		// `reserved`: what the small map takes at the right. The items of a tool stay out of it.
		Click Draw(const Status& status, const Texts& texts, float scale, float reserved);
		// The small button that brings the city interface back.
		bool DrawReturnButton(float scale);
		// Opens the items of this tool, as a click does.
		void Open(const Tool* tool) { open_ = tool; }
		bool IsOpen() const { return open_ != nullptr; }

		// Where the toolbar ends at the right, and where the status bar begins.
		float ToolbarRight() const { return toolbarRight_; }
		static float StatusHeight(float scale);
		// How much of the bottom of the screen the bars take.
		static float Height(float scale);

	private:
		void DrawStatus(const Status& status, const Texts& texts, float scale, Click& click);
		void DrawToolbar(const Status& status, const Texts& texts, float scale, float reserved, Click& click);
		void DrawItems(const Texts& texts, float bottom, float scale, float reserved, Click& click);

		const IconSet& icons_;
		const Tool* open_ = nullptr;
		float toolbarRight_ = 0.0f;
	};
}
