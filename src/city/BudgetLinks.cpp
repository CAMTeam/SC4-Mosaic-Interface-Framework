// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * A link calls game.window_budget of the game's scripts (0x0040C870). It sends the message 0xEA5BDFBC to the view, and the
//    view (0x007E7830) posts a click on one of the buttons of the original budget to the window of that budget.
//  * That click looks like one of the player: a command message with 0x287259F6 and the button. The budget (the object at
//    0x2E8 of the view, vtable 0x00AB4A40) gets it as a message filter of its window (0x00768750). Its filter is at 8 of the
//    object, and the object that has the window is at 0x10 (slot 3 gives the window).
//  * New filters are the last ones (0x0099D832, 0x0090DBCD). The first one that returns true ends the message (0x0099CD18),
//    but the budget returns false. So its filter has to be added again after the one of MOSAIC.
// Confidence: probable. Not yet tested in game.

#include "city/BudgetLinks.h"
#include "budget/BudgetModel.h"
#include "core/Log.h"

#include "cGZMessage.h"
#include "cIGZWin.h"
#include "cIGZWinBtn.h"
#include "cIGZWinMessageFilter.h"
#include "cISC4View3DWin.h"

#include <utility>

namespace
{
	constexpr std::size_t kBudgetOffset = 0x2E8;
	constexpr std::size_t kFilterOffset = 8;
	constexpr std::size_t kWindowOwnerOffset = 0x10;
	constexpr std::size_t kGetWindowSlot = 3;
	constexpr uintptr_t kBudgetTable = 0x00AB4A40, kFilterTable = 0x00AB4A2C;

	// One for all cities. It lives as long as the DLL: the window of a closed city may still have it.
	class Filter final : public cIGZWinMessageFilter
	{
	public:
		bool QueryInterface(uint32_t iid, void** result) override
		{
			if (iid != GZIID_cIGZWinMessageFilter && iid != GZIID_cIGZUnknown) return false;
			*result = static_cast<cIGZWinMessageFilter*>(this);
			return true;
		}
		uint32_t AddRef() override { return 1; }
		uint32_t Release() override { return 1; }

		bool DoMessage(cIGZWin*, cGZMessage& message) override
		{
			if (!isTaking || message.dwMessageType != cIGZWin::tWinProcMessageTypes::Command ||
				message.dwData1 != cIGZWinBtn::tBtnWinProcCommands::Activated || !Budget::TargetOf(message.dwData2)) return false;
			last = message.dwData2;
			return true;
		}

		bool isTaking = false;
		std::optional<uint32_t> last;
	};

	Filter& TheFilter()
	{
		static Filter filter;
		return filter;
	}

	uintptr_t ReadPointer(const void* object, std::size_t offset) { return *reinterpret_cast<const uintptr_t*>(static_cast<const uint8_t*>(object) + offset); }
}

void City::BudgetLinks::Listen(cISC4View3DWin& view)
{
	uint8_t* const budget = reinterpret_cast<uint8_t*>(ReadPointer(&view, kBudgetOffset));
	void* const owner = budget ? reinterpret_cast<void*>(ReadPointer(budget, kWindowOwnerOffset)) : nullptr;
	if (!owner || ReadPointer(budget, 0) != kBudgetTable || ReadPointer(budget, kFilterOffset) != kFilterTable)
	{
		Log::Write(Log::Level::Warning, "The original budget was not found: links of the advisors open its window.");
		return;
	}
	using GetWindow = cIGZWin*(__thiscall*)(void*);
	cIGZWin* const window = (*reinterpret_cast<GetWindow**>(owner))[kGetWindowSlot](owner);
	if (!window) return;
	cIGZWinMessageFilter* const original = reinterpret_cast<cIGZWinMessageFilter*>(budget + kFilterOffset);
	window->RemoveMessageFilter(original);
	window->RemoveMessageFilter(&TheFilter());   // not there, unless this window had it before
	window->AddMessageFilter(&TheFilter());
	window->AddMessageFilter(original);
}

void City::BudgetLinks::Take(bool isTaking)
{
	TheFilter().isTaking = isTaking;
	if (!isTaking) TheFilter().last.reset();
}

std::optional<uint32_t> City::BudgetLinks::Last() { return std::exchange(TheFilter().last, {}); }
