#include "budget/BudgetFeature.h"
#include "budget/BudgetReader.h"

#include <Windows.h>
#include <utility>

namespace
{
	constexpr uint64_t kReadMilliseconds = 500;
}

void Budget::Feature::SetCity(cISC4City*)
{
	panel_.Close();
	change_ = {};
	isRead_ = false;
	nextRead_ = 0;
}

void Budget::Feature::Render(const City::Texts& texts, Population::NumberStyle style, float reserved, float bottom, float scale)
{
	if (!isRead_) return;
	Change change = panel_.Draw(data_, texts, style, reserved, bottom, scale);
	if (change.kind != Change::Kind::None) change_ = std::move(change);
}

bool Budget::Feature::Work(cISC4City& city)
{
	const Change change = std::exchange(change_, {});
	if (!panel_.IsOpen()) { nextRead_ = 0; return false; }
	if (change.kind == Change::Kind::Details) { panel_.Close(); return true; }
	const uint64_t now = GetTickCount64();
	// After a change at once: the window shows what the game made of it.
	if (change.kind != Change::Kind::None) Apply(city, change);
	else if (now < nextRead_ && data_.offer.amount == panel_.Loan()) return false;
	nextRead_ = now + kReadMilliseconds;
	isRead_ = Read(city, panel_.Loan(), data_);
	return false;
}
