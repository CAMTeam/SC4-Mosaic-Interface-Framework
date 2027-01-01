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
	constexpr uint64_t kPaintMilliseconds = 66;    // for what moves
}

bool Dialogs::Feature::IsDialogShown() const
{
	return std::any_of(mirrors_.begin(), mirrors_.end(), [](const auto& mirror) { return mirror.second.dialog.isModal; });
}

void Dialogs::Feature::RenderWindows(float scale, float bottom)
{
	const bool isBehind = IsDialogShown();
	for (const uint64_t id : order_)
		if (Mirror& mirror = mirrors_.at(id); !mirror.dialog.isModal) RenderMirror(mirror, scale, bottom, isBehind);
}

void Dialogs::Feature::RenderDialog(float scale)
{
	for (auto& [id, mirror] : mirrors_) if (mirror.dialog.isModal) RenderMirror(mirror, scale, ImGui::GetIO().DisplaySize.y, false);
}

void Dialogs::Feature::RenderMirror(Mirror& mirror, float scale, float bottom, bool isBehind)
{
	Action action = mirror.panel.Draw(mirror.dialog, [&mirror](uint64_t control) { return mirror.pictures.Get(control); }, scale, bottom, isBehind);
	if (action.kind != Action::Kind::None) actions_.push_back(std::move(action));
}

void Dialogs::Feature::Work(cIGZWinMgr& manager, cIGZWin& parent)
{
	std::vector<cRZAutoRefCount<cIGZWin>> windows = OpenWindows(parent);
	if (auto dialog = OpenDialog(manager)) windows.push_back(std::move(dialog));
	std::vector<uint64_t> order;
	for (const auto& window : windows) order.push_back(IdOf(*window));

	const std::vector<Action> actions = std::exchange(actions_, {});
	for (const Action& action : actions)
	{
		const auto window = std::find(order.begin(), order.end(), action.dialog);
		if (window != order.end()) Do(manager, *windows[static_cast<std::size_t>(window - order.begin())], action);
	}

	// The window of a city moves with the region.
	for (std::size_t n = 0; n < windows.size(); ++n)
	{
		const auto found = mirrors_.find(order[n]);
		if (found == mirrors_.end()) continue;
		Mirror& mirror = found->second;
		int32_t left = 0, top = 0;
		Corner(*windows[n], left, top);
		Area& place = mirror.dialog.place;
		place = { place.left + left - mirror.left, place.top + top - mirror.top, place.right + left - mirror.left, place.bottom + top - mirror.top };
		mirror.left = left;
		mirror.top = top;
	}

	// At once when a window opens or closes, so that the original is hardly seen.
	const uint64_t now = GetTickCount64();
	const bool isSame = order == order_;
	const bool readsAll = !isSame || !actions.empty() || now >= nextRead_;
	if (!readsAll && now < nextPaint_) return;
	nextPaint_ = now + kPaintMilliseconds;
	if (readsAll) nextRead_ = now + (actions.empty() ? kReadMilliseconds : kAnswerMilliseconds);
	std::erase_if(mirrors_, [&](const auto& mirror) { return std::find(order.begin(), order.end(), mirror.first) == order.end(); });
	order_.clear();
	for (std::size_t n = 0; n < windows.size(); ++n)
	{
		Mirror& mirror = mirrors_.try_emplace(order[n], service_).first->second;
		if (readsAll)
		{
			std::optional<Dialog> dialog = Read(*windows[n]);
			if (!dialog) { mirrors_.erase(order[n]); continue; }
			mirror.dialog = std::move(*dialog);
			Corner(*windows[n], mirror.left, mirror.top);
		}
		mirror.pictures.Read(*windows[n], mirror.dialog, !readsAll);
		order_.push_back(order[n]);
	}
}

void Dialogs::Feature::Forget()
{
	mirrors_.clear();
	order_.clear();
	actions_.clear();
	nextRead_ = 0;
}
