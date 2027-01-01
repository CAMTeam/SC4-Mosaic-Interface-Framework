#include "dialogs/DialogFeature.h"
#include "dialogs/DialogReader.h"

#include "cIGZWin.h"
#include "cIGZWinMgr.h"

#include <Windows.h>
#include <algorithm>
#include <utility>

namespace
{
	constexpr uint64_t kReadMilliseconds = 250;
	constexpr uint64_t kAnswerMilliseconds = 50;   // the game handles a click only after this
}

void Dialogs::Feature::Render(float scale)
{
	// A dialog that MOSAIC cannot draw must not be covered by the ones behind it.
	if (!order_.empty() && !mirrors_.contains(order_.back())) return;
	for (const uint64_t id : order_)
	{
		const auto found = mirrors_.find(id);
		if (found == mirrors_.end()) continue;
		Mirror& mirror = found->second;
		Action action = mirror.panel.Draw(mirror.dialog, [&mirror](uint64_t control) { return mirror.pictures.Get(control); }, scale, id != order_.back());
		if (action.kind != Action::Kind::None) actions_.push_back(std::move(action));
	}
}

void Dialogs::Feature::Work(cIGZWinMgr& manager)
{
	const std::vector<Action> actions = std::exchange(actions_, {});
	if (!manager.IsModal() && order_.empty()) return;
	const std::vector<cRZAutoRefCount<cIGZWin>> windows = OpenDialogs(manager);
	std::vector<uint64_t> order;
	for (const auto& window : windows) order.push_back(IdOf(*window));
	const uint64_t now = GetTickCount64();
	for (const Action& action : actions)
		if (!windows.empty() && action.dialog == order.back()) Do(manager, *windows.back(), action);
	if (!actions.empty()) nextRead_ = std::min(nextRead_, now + kAnswerMilliseconds);

	// At once when a dialog opens or closes, so that the original is hardly seen.
	if (order == order_ && now < nextRead_) return;
	order_ = order;
	nextRead_ = now + kReadMilliseconds;
	std::erase_if(mirrors_, [&](const auto& mirror) { return std::find(order.begin(), order.end(), mirror.first) == order.end(); });
	for (std::size_t n = 0; n < windows.size(); ++n)
	{
		std::optional<Dialog> dialog = Read(*windows[n]);
		if (!dialog) { mirrors_.erase(order[n]); continue; }
		Mirror& mirror = mirrors_.try_emplace(order[n], service_).first->second;
		mirror.dialog = std::move(*dialog);
		mirror.pictures.Read(*windows[n], mirror.dialog);
	}
}

void Dialogs::Feature::Forget()
{
	mirrors_.clear();
	order_.clear();
	actions_.clear();
	nextRead_ = 0;
}
