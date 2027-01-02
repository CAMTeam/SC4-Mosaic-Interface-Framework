// Draws the city interface with ImGui: the toolbar and the bar under it. It knows nothing of the game:
// tests/preview.cpp draws it without one.
#pragma once
#include "city/Places.h"
#include "city/StatusModel.h"
#include "city/Tools.h"
#include "icons/IconSet.h"

#include <span>
#include <vector>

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

		Click Draw(const Status& status, const Texts& texts, float scale, const Places& places);
		// The same in the region view. `on`: the buttons that are down. `unusable`: those that do nothing now.
		struct Marks
		{
			std::vector<uint32_t> on, unusable;
		};
		Click Draw(const RegionStatus& status, const Marks& marks, const Texts& texts, float scale, const Places& places);
		// What the buttons need, also when the screen is narrower.
		static float ToolbarWidth(std::span<const Tool> tools, float scale);
		// The small button that brings the city interface back.
		bool DrawReturnButton(float scale);
		// Opens the items of this tool, as a click does.
		void Open(const Tool* tool) { open_ = tool; }
		bool IsOpen() const { return open_ != nullptr; }

	private:
		void DrawNumbers(const Status& status, const Texts& texts, float scale, const Box& place, Click& click);
		void DrawStatus(const Status& status, const Texts& texts, float scale, const Box& place, Click& click);
		void DrawStatus(const RegionStatus& status, const Texts& texts, float scale, const Box& place);
		void DrawToolbar(std::span<const Tool> tools, const Marks& marks, const Texts& texts, float scale, const Places& places, Click& click);
		void DrawItems(const Texts& texts, float scale, const Room& room, Click& click);

		const IconSet& icons_;
		const Tool* open_ = nullptr;
		const Tool* shown_ = nullptr;   // the open one of the last frame
	};
}
