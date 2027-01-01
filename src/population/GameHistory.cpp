#include "population/GameHistory.h"

#include "cISC4HistoryWarehouse.h"

namespace
{
	constexpr int32_t kLongerThanAnyCity = 300 * 365;

	// gzcom-dll declares Clone as bool, but the game's (0x00912E9F) returns nothing: look at the date instead.
	cRZAutoRefCount<cIGZDate> CopyOf(cIGZDate& date)
	{
		cRZAutoRefCount<cIGZDate> copy;
		date.Clone(copy.AsPPObj());
		return copy;
	}
}

Population::GameHistory::GameHistory(cISC4HistoryWarehouse& warehouse, cIGZDate& today)
	: warehouse_(warehouse), today_(today), day_(CopyOf(today)), longAgo_(CopyOf(today))
{
	if (longAgo_) *longAgo_ -= kLongerThanAnyCity;
}

std::optional<float> Population::GameHistory::At(uint32_t series, int32_t daysAgo)
{
	float value = 0.0f;
	if (!warehouse_.GetPoint(series, DayOf(daysAgo), value)) return std::nullopt;   // 0x00476490
	return value;
}

bool Population::GameHistory::ReachesBack(uint32_t series, int32_t daysAgo)
{
	// GetCount (0x00476160) also counts the next point after the period, and the first one of the series when the whole
	// period is before it. So 1 can mean "nothing that old", 2 cannot.
	float points = 0.0f;
	return warehouse_.GetCount(series, *longAgo_, DayOf(daysAgo), points) && points >= 2.0f;
}

cIGZDate& Population::GameHistory::DayOf(int32_t daysAgo)
{
	day_->Copy(today_);
	*day_ -= daysAgo;
	return *day_;
}
