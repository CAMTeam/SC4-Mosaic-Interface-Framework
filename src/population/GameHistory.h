// The history of the open city, from the history warehouse of the game.
#pragma once
#include "population/PopulationHistory.h"

#include "cIGZDate.h"
#include "cRZAutoRefCount.h"

class cISC4HistoryWarehouse;

namespace Population
{
	class GameHistory final : public HistorySource
	{
	public:
		GameHistory(cISC4HistoryWarehouse& warehouse, cIGZDate& today);

		// Use the functions below only when it is.
		bool IsReady() const { return day_ && longAgo_; }
		std::optional<float> At(uint32_t series, int32_t daysAgo) override;
		bool ReachesBack(uint32_t series, int32_t daysAgo) override;
		// Until the next call.
		cIGZDate& DayOf(int32_t daysAgo);

	private:
		cISC4HistoryWarehouse& warehouse_;
		cIGZDate& today_;
		cRZAutoRefCount<cIGZDate> day_;
		cRZAutoRefCount<cIGZDate> longAgo_;
	};
}
