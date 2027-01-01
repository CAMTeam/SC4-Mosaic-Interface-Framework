#include "dialogs/DialogFeature.h"
#include "dialogs/DialogReader.h"

#include "cIGZWinMgr.h"

#include <Windows.h>
#include <utility>

namespace
{
	constexpr uint64_t kReadMilliseconds = 250;
}

void Dialogs::Feature::Render(float scale)
{
	if (!dialog_) return;
	Action action = panel_.Draw(*dialog_, [this](uint64_t control) { return pictures_.Get(control); }, scale);
	if (action.kind != Action::Kind::None) actions_.push_back(std::move(action));
}

void Dialogs::Feature::Work(cIGZWinMgr& manager)
{
	const std::vector<Action> actions = std::exchange(actions_, {});
	for (const Action& action : actions) Do(manager, action);
	// At once when a dialog opens or closes, so that the original is hardly seen.
	const int32_t open = manager.GetModalNestCount();   // one dialog can open another
	const bool isOpen = open > 0;
	const uint64_t now = GetTickCount64();
	if (!isOpen && !dialog_) return;
	if (isOpen && actions.empty() && open == open_ && now < nextRead_) return;
	open_ = open;
	nextRead_ = isOpen ? now + kReadMilliseconds : 0;
	dialog_ = Read(manager);
	if (dialog_) pictures_.Read(manager, *dialog_);
	else panel_.Reset();
}

void Dialogs::Feature::Forget()
{
	dialog_.reset();
	panel_.Reset();
	actions_.clear();
	nextRead_ = 0;
	open_ = 0;
}
