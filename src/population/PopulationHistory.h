// Reads past values from the history the game keeps for its graphs. No game headers here, so the tests can run it.
#pragma once
#include <cstdint>
#include <optional>

namespace Population
{
	class HistorySource
	{
	public:
		virtual ~HistorySource() = default;

		// The game's GetPoint for that day. What it returns is not always the recorded value:
		//  * before the first point: the first point; after the last point: the last point;
		//  * between two points: the value on the line between them;
		//  * exactly on a point with one on each side: a line fitted to the three, which can be far from the point.
		// Empty only when the series has no points.
		virtual std::optional<float> At(uint32_t series, int32_t daysAgo) = 0;

		// True when the series has a point on that day or before it, and a later one.
		virtual bool ReachesBack(uint32_t series, int32_t daysAgo) = 0;
	};

	// The value of a past day. Empty when the city has no history that old.
	std::optional<float> PastValue(HistorySource& history, uint32_t series, int32_t daysAgo);
	// The same without the check that the history is that old: then it is the first value of the series.
	std::optional<float> ValueOf(HistorySource& history, uint32_t series, int32_t daysAgo);
	// How many steps of `days` days the series goes back, at most `steps`.
	int32_t StepsBack(HistorySource& history, uint32_t series, int32_t steps, int32_t days);
}
