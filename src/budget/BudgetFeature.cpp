#include "budget/BudgetFeature.h"
#include "budget/BudgetReader.h"
#include "budget/DealReader.h"

#include <Windows.h>
#include <utility>

namespace
{
	constexpr uint64_t kReadMilliseconds = 500;
	// To look for possible deals the game also brings the data of the region up to date (0x006D2A20).
	constexpr uint64_t kProposalsMilliseconds = 10000;
}

void Budget::Feature::SetCity(cISC4City*)
{
	panel_.Close();
	change_ = {};
	isRead_ = false;
	nextRead_ = 0;
	nextProposals_ = 0;
	data_ = {};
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
	const bool showsDeals = panel_.CurrentPage() == Page::Neighbours;
	if (!showsDeals) { data_.hasDeals = false; nextProposals_ = 0; }
	const bool isMissing = data_.offer.amount != panel_.Loan() || buildings_ != panel_.DepartmentWithBuildings() || (showsDeals && !data_.hasDeals);
	// After a change at once: the window shows what the game made of it.
	if (change.kind == Change::Kind::Deal) { ApplyDeal(city, change); nextProposals_ = 0; }
	else if (change.kind != Change::Kind::None) Apply(city, change);
	else if (now < nextRead_ && !isMissing) return false;
	nextRead_ = now + kReadMilliseconds;
	buildings_ = panel_.DepartmentWithBuildings();
	isRead_ = Read(city, panel_.Loan(), panel_.DepartmentWithBuildings(), data_);
	if (!showsDeals) return false;
	const bool withProposals = now >= nextProposals_;
	if (withProposals) nextProposals_ = now + kProposalsMilliseconds;
	ReadDeals(city, withProposals, data_.deals);
	data_.hasDeals = true;
	return false;
}
