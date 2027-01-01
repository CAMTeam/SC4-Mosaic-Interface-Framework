#include "dialogs/DialogFeature.h"
#include "dialogs/DialogReader.h"

#include "cIGZWin.h"
#include "cIGZWinMgr.h"

#include <Windows.h>
#include <utility>

namespace
{
	constexpr uint64_t kReadMilliseconds = 250;
	constexpr uint64_t kAnswerMilliseconds = 50;   // the game handles a click only after this
}

void Dialogs::Feature::Render(float scale)
{
	for (auto& [id, mirror] : mirrors_)
	{
		Action action = mirror.panel.Draw(mirror.dialog, [&mirror](uint64_t control) { return mirror.pictures.Get(control); }, scale);
		if (action.kind != Action::Kind::None) actions_.push_back(std::move(action));
	}
}

void Dialogs::Feature::Work(cIGZWinMgr& manager)
{
	const std::vector<Action> actions = std::exchange(actions_, {});
	// At once when a dialog opens or closes, so that the original is hardly seen.
	const int32_t open = manager.GetModalNestCount();   // one dialog can open another
	const uint64_t now = GetTickCount64();
	if (open == 0 && mirrors_.empty()) return;
	if (actions.empty() && open == open_ && now < nextRead_) return;
	open_ = open;
	nextRead_ = now + (actions.empty() ? kReadMilliseconds : kAnswerMilliseconds);

	const auto window = OpenDialog(manager);
	const uint64_t id = window ? IdOf(*window) : 0;
	for (const Action& action : actions) if (window && action.dialog == id) Do(manager, *window, action);
	std::erase_if(mirrors_, [id](const auto& mirror) { return mirror.first != id; });
	if (!window) return;
	std::optional<Dialog> dialog = Read(*window);
	if (!dialog) { mirrors_.clear(); return; }
	Mirror& mirror = mirrors_.try_emplace(id, service_).first->second;
	mirror.dialog = std::move(*dialog);
	mirror.pictures.Read(*window, mirror.dialog);
}

void Dialogs::Feature::Forget()
{
	mirrors_.clear();
	actions_.clear();
	nextRead_ = 0;
	open_ = 0;
}
