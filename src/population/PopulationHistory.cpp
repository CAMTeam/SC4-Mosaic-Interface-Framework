#include "population/PopulationHistory.h"

#include <algorithm>

std::optional<float> Population::PastValue(HistorySource& history, uint32_t series, int32_t daysAgo)
{
	// Without this check a young city would show the change since its first record as the change of the whole period.
	return history.ReachesBack(series, daysAgo) ? ValueOf(history, series, daysAgo) : std::nullopt;
}

int32_t Population::StepsBack(HistorySource& history, uint32_t series, int32_t steps, int32_t days)
{
	int32_t reached = 0, tooFar = steps + 1;
	while (tooFar - reached > 1)
	{
		const int32_t middle = reached + (tooFar - reached) / 2;
		(history.ReachesBack(series, middle * days) ? reached : tooFar) = middle;
	}
	return reached;
}

std::optional<float> Population::ValueOf(HistorySource& history, uint32_t series, int32_t daysAgo)
{
	const std::optional<float> before = history.At(series, daysAgo + 1);
	const std::optional<float> day = history.At(series, daysAgo);
	const std::optional<float> after = history.At(series, daysAgo - 1);
	if (!before || !day || !after) return std::nullopt;
	// The population is recorded about once a month, so at most one of three days in a row falls on a point, where the
	// game's answer jumps (see At). The middle value of the three is never that jump.
	return std::max(std::min(*before, *day), std::min(std::max(*before, *day), *after));
}
