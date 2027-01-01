// The links to the budget in the messages of the advisors, taken before the original window gets them.
#pragma once
#include <cstdint>
#include <optional>

class cISC4View3DWin;

namespace City::BudgetLinks
{
	// Once for every city that opens, outside of drawing. Without it, or when it fails, the links open the original window.
	void Listen(cISC4View3DWin& view);
	// False: the original window gets the links again. For when its interface is shown, and when the city closes.
	void Take(bool isTaking);
	// The button of the original window that a link would have pressed since the last call.
	std::optional<uint32_t> Last();
}
