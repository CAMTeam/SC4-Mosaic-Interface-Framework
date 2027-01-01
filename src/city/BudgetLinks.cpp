// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * A link calls game.window_budget of the game's scripts (0x0040C870). It sends the message 0xEA5BDFBC to the view, and the
//    view (0x007E7830) posts a click on one of the buttons of the original budget to the window of that budget.
//  * That click looks like one of the player: a command message with 0x287259F6 and the button. The budget (the object at
//    0x2E8 of the view, vtable 0x00AB4A40) gets it as the window procedure of that window (0x00765B5B, 0x00768750). The
//    object for the window is at 0x10 of the budget, the procedure is at 8 (vtable 0x00AB4A2C).
//  * SetWinProc (0x009998C8) tells the old procedure that it goes and the new one that it comes, and the budget then stops or
//    begins to follow the changes in the city (0x007648D0). When the city closes it sets no procedure (0x007649A3).
//  * The procedure is called before the message filters of the window (0x0099A318), so a filter would come too late.
// Confidence: probable. Not yet tested in game.

#include "city/BudgetLinks.h"
#include "budget/BudgetModel.h"
#include "core/Log.h"

#include "cGZMessage.h"
#include "cIGZWin.h"
#include "cIGZWinBtn.h"
#include "cIGZWinGen.h"
#include "cIGZWinProc.h"
#include "cISC4View3DWin.h"
#include "cRZAutoRefCount.h"

#include <utility>

namespace
{
	constexpr std::size_t kBudgetOffset = 0x2E8;
	constexpr std::size_t kProcedureOffset = 8;
	constexpr std::size_t kWindowOffset = 0x10;
	constexpr uintptr_t kBudgetTable = 0x00AB4A40, kProcedureTable = 0x00AB4A2C;
	constexpr uint32_t kIsRemoved = 0xA2BF8AD6;   // the last message that a procedure gets

	bool isTaking = false;
	std::optional<uint32_t> last;
	const cIGZWinProc* installed = nullptr;   // only compared

	// Stands before the procedure of the original budget and passes everything on but the links. Every city has its own, which
	// lives as long as the window of the budget.
	class Procedure final : public cIGZWinProc
	{
	public:
		explicit Procedure(cIGZWinProc& original) : original_(&original, cRZAutoRefCount<cIGZWinProc>::kAddRef) {}
		virtual ~Procedure() = default;

		bool QueryInterface(uint32_t iid, void** result) override
		{
			if (iid != GZIID_cIGZWinProc && iid != GZIID_cIGZUnknown) return original_ && original_->QueryInterface(iid, result);
			*result = static_cast<cIGZWinProc*>(this);
			AddRef();
			return true;
		}
		uint32_t AddRef() override { return ++references_; }
		uint32_t Release() override
		{
			const uint32_t left = --references_;
			if (left == 0) delete this;
			return left;
		}

		bool DoWinProcMessage(cIGZWin* window, cGZMessage& message) override
		{
			if (isTaking && message.dwMessageType == cIGZWin::tWinProcMessageTypes::Command &&
				message.dwData1 == cIGZWinBtn::tBtnWinProcCommands::Activated && Budget::TargetOf(message.dwData2))
			{
				last = message.dwData2;
				return true;
			}
			const cRZAutoRefCount<cIGZWinProc> next(original_);   // it can go during the call
			if (!next) return false;
			const bool isDone = next->DoWinProcMessage(window, message);
			if (message.dwMessageType == kIsRemoved) original_.Reset();
			return isDone;
		}

		bool DoWinMsg(cIGZWin* window, uint32_t message, uint32_t data1, uint32_t data2, uint32_t data3) override
		{
			const cRZAutoRefCount<cIGZWinProc> next(original_);
			return next && next->DoWinMsg(window, message, data1, data2, data3);
		}

	private:
		cRZAutoRefCount<cIGZWinProc> original_;
		uint32_t references_ = 0;
	};

	uintptr_t ReadPointer(const void* object, std::size_t offset) { return *reinterpret_cast<const uintptr_t*>(static_cast<const uint8_t*>(object) + offset); }
}

void City::BudgetLinks::Listen(cISC4View3DWin& view)
{
	uint8_t* const budget = reinterpret_cast<uint8_t*>(ReadPointer(&view, kBudgetOffset));
	const bool isBudget = budget && ReadPointer(budget, 0) == kBudgetTable && ReadPointer(budget, kProcedureOffset) == kProcedureTable;
	cIGZWinGen* const window = isBudget ? reinterpret_cast<cIGZWinGen*>(ReadPointer(budget, kWindowOffset)) : nullptr;
	cIGZWinProc* const current = window ? window->GetWinProc() : nullptr;
	if (current && current == installed) return;
	// Another plugin can have its own procedure there: then the links stay as they are.
	if (!current || current != reinterpret_cast<cIGZWinProc*>(budget + kProcedureOffset))
	{
		Log::Write(Log::Level::Warning, "The original budget was not found: links of the advisors open its window.");
		return;
	}
	Procedure* const procedure = new Procedure(*current);
	installed = procedure;
	window->SetWinProc(procedure);   // the window takes the only reference (0x0099994D)
}

void City::BudgetLinks::Take(bool take)
{
	isTaking = take;
	if (!take) last.reset();
}

std::optional<uint32_t> City::BudgetLinks::Last() { return std::exchange(last, {}); }
