// Where the bars and the windows beside the city are. A theme can choose it (ThemeFile.h). No game and no ImGui here.
#pragma once

namespace Theme
{
	enum class Side { Left, Middle, Right };

	struct Corner
	{
		bool isTop = false;
		Side side = Side::Middle;
	};

	struct Layout
	{
		bool isStatusOnTop = false;              // the bar with the date and the funds
		Corner toolbar{ false, Side::Middle };
		Corner map{ false, Side::Right };
		Side population = Side::Left;            // the data views are at the other side
	};
	inline Layout layout;   // the one in use
}
