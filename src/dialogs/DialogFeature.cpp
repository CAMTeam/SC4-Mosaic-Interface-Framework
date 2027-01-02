#include "dialogs/DialogFeature.h"
#include "core/Log.h"
#include "dialogs/DialogReader.h"

#include "cIGZWin.h"
#include "cIGZWinMgr.h"

#include <Windows.h>
#include <algorithm>
#include <ranges>
#include <utility>

namespace
{
	constexpr uint64_t kPaintMilliseconds = 33;    // for what moves
	constexpr uint64_t kSlowMilliseconds = 20;     // longer than a frame should take
	constexpr int kMostSlowLines = 10;             // in the log

	void LogSlow(uint64_t milliseconds, std::size_t windows)
	{
		static int lines = 0;
		if (milliseconds < kSlowMilliseconds || lines >= kMostSlowLines) return;
		++lines;
		Log::Write(Log::Level::Info, "Reading %u windows took %u milliseconds.", static_cast<unsigned>(windows), static_cast<unsigned>(milliseconds));
	}

	// ImGui never forgets a name and the place of its window, so no two stacks may have the same number.
	uint32_t NewStackNumber()
	{
		static uint32_t last = 0;
		return ++last;
	}

	std::vector<uint64_t> IdsOf(const std::vector<cRZAutoRefCount<cIGZWin>>& originals)
	{
		std::vector<uint64_t> ids;
		for (const auto& original : originals) ids.push_back(Dialogs::IdOf(*original));
		return ids;
	}
}

Dialogs::Feature::Feature(cIGZImGuiService& service, const IconSet& icons) : service_(service), icons_(icons), stackNumber_(NewStackNumber()) {}

void Dialogs::Feature::RenderWindows(float scale, float top, float bottom)
{
	if (IsOriginalInFront()) return;
	// ImGui puts each new one behind all others: the front one goes first. See Stack.
	for (const uint64_t id : std::views::reverse(windows_)) RenderMirror(id, scale, top, bottom, !dialogs_.empty());
}

void Dialogs::Feature::RenderDialogs(float scale)
{
	if (IsOriginalInFront()) return;
	for (const uint64_t id : dialogs_) RenderMirror(id, scale, 0.0f, ImGui::GetIO().DisplaySize.y, id != dialogs_.back());
}

// A dialog that MOSAIC cannot draw must not be covered by the windows behind it.
bool Dialogs::Feature::IsOriginalInFront() const { return !dialogs_.empty() && !mirrors_.contains(dialogs_.back()); }

void Dialogs::Feature::RenderMirror(uint64_t id, float scale, float top, float bottom, bool isBehind)
{
	const auto found = mirrors_.find(id);
	if (found == mirrors_.end()) return;
	Mirror& mirror = found->second;
	Action action = mirror.panel.Draw(mirror.dialog, [&mirror](uint64_t control) { return mirror.pictures.Get(control); }, icons_, scale, top, bottom, isBehind);
	if (action.kind == Action::Kind::Press || action.kind == Action::Kind::Drag) held_ = action;
	if (action.kind == Action::Kind::Drop) held_.reset();
	if (action.kind != Action::Kind::None) actions_.push_back(std::move(action));
}

void Dialogs::Feature::Work(cIGZWinMgr& manager, cIGZWin& parent, std::span<const uint32_t> without)
{
	// Copies: std::erase_if would take one reference over by another, and the one of gzcom-dll then keeps its window for good.
	Originals originals;
	for (const auto& window : OpenWindows(parent))
		if (std::find(without.begin(), without.end(), window->GetID()) == without.end()) originals.push_back(window);
	const std::vector<uint64_t> windows = IdsOf(originals);
	const Originals waiting = OpenDialogs(manager);
	const std::vector<uint64_t> dialogs = IdsOf(waiting);
	originals.insert(originals.end(), waiting.begin(), waiting.end());

	const uint64_t now = GetTickCount64();
	// Moving a window changes nothing in it.
	const bool hasUsed = std::any_of(actions_.begin(), actions_.end(), [](const Action& action) { return action.kind != Action::Kind::Move; });
	if (hasUsed) reading_.Wake(now);
	PassOn(manager, parent, originals);
	Follow(originals);

	// At once when a window opens or closes, so that the original is hardly seen.
	const bool isSame = windows == windows_ && dialogs == dialogs_;
	if (!isSame || reading_.IsDue(now))
	{
		// The game fills a new window, or paints into it for the first time, only after this.
		if (!isSame) reading_.Wake(now);
		windows_ = windows;
		dialogs_ = dialogs;
		nextPaint_ = now + kPaintMilliseconds;
		ReadAll(originals);
		Stack();
		const uint64_t took = GetTickCount64() - now;
		reading_.Done(now, took);
		LogSlow(took, originals.size());
	}
	else if (now >= nextPaint_)
	{
		nextPaint_ = now + kPaintMilliseconds;
		for (const auto& original : originals)
			if (const auto found = mirrors_.find(IdOf(*original)); found != mirrors_.end()) found->second.pictures.Read(*original, found->second.dialog, true);
	}
}

// Only the front dialog can be used while there is one.
void Dialogs::Feature::PassOn(cIGZWinMgr& manager, const cIGZWin& parent, const Originals& originals)
{
	const std::vector<Action> actions = std::exchange(actions_, {});
	const bool hasDialog = !originals.empty() && originals.back()->GetFlag(cIGZWin::WinFlag_Modal);
	for (const Action& action : actions)
		for (const auto& original : originals)
		{
			if (IdOf(*original) != action.dialog || (hasDialog && original != originals.back())) continue;
			if (action.kind == Action::Kind::Move) MoveWithGroup(*original, parent, action.x, action.y);
			else Do(manager, *original, action);
		}
}

// A window can move, such as the one of a city with its region.
void Dialogs::Feature::Follow(const Originals& originals)
{
	for (const auto& original : originals)
	{
		const auto found = mirrors_.find(IdOf(*original));
		if (found == mirrors_.end()) continue;
		Mirror& mirror = found->second;
		int32_t left = 0, top = 0;
		Corner(*original, left, top);
		const int32_t x = left - mirror.left, y = top - mirror.top;
		Area& place = mirror.dialog.place;
		place = { place.left + x, place.top + y, place.right + x, place.bottom + y };
		mirror.left = left;
		mirror.top = top;
	}
}

void Dialogs::Feature::ReadAll(const Originals& originals)
{
	const std::vector<uint64_t> ids = IdsOf(originals);
	std::erase_if(mirrors_, [&](const auto& mirror) { return std::find(ids.begin(), ids.end(), mirror.first) == ids.end(); });
	for (const auto& original : originals)
	{
		const uint64_t id = IdOf(*original);
		std::optional<Dialog> dialog = Read(*original);
		if (!dialog) { mirrors_.erase(id); continue; }
		const auto [place, isNew] = mirrors_.try_emplace(id, service_);
		Mirror& mirror = place->second;
		if (isNew && !dialog->look.problem.empty()) Log::Write(Log::Level::Warning, "The caption for MOSAIC in a window: %s", dialog->look.problem.c_str());
		dialog->stack = mirror.dialog.stack;
		mirror.dialog = std::move(*dialog);
		Corner(*original, mirror.left, mirror.top);
		mirror.pictures.Read(*original, mirror.dialog);
	}
}

// The windows must lie on each other as in the game. ImGui has no way to order them: when its order is wrong, all of them
// become new ones.
void Dialogs::Feature::Stack()
{
	std::vector<Placed> placed;
	for (const uint64_t id : windows_) if (const auto found = mirrors_.find(id); found != mirrors_.end()) placed.push_back({ id, found->second.dialog.place });
	// One that comes back would get its old place.
	const std::vector<uint64_t> before = stack_;
	const bool hasReturned = std::any_of(placed.begin(), placed.end(), [&](const Placed& window) {
		return named_.contains(window.id) && std::find(before.begin(), before.end(), window.id) == before.end(); });
	if (hasReturned) stack_.clear();
	if (!UpdateStack(stack_, placed) || hasReturned)
	{
		stackNumber_ = NewStackNumber();
		named_.clear();
		if (held_)
		{
			// The new window of ImGui does not know that the mouse holds something: let it go.
			held_->kind = Action::Kind::Drop;
			actions_.push_back(*std::exchange(held_, std::nullopt));
		}
	}
	for (const Placed& window : placed)
	{
		mirrors_.at(window.id).dialog.stack = stackNumber_;
		named_.insert(window.id);
	}
}

void Dialogs::Feature::Forget()
{
	mirrors_.clear();
	windows_.clear();
	dialogs_.clear();
	stack_.clear();
	named_.clear();
	stackNumber_ = NewStackNumber();
	held_.reset();
	actions_.clear();
	reading_ = Pace(kReadMilliseconds);
	ForgetPictures();
}
