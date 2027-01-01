#include "population/PopulationHistory.h"

#include <algorithm>

std::optional<float> Population::PastValue(HistorySource& history, uint32_t series, int32_t daysAgo)
{
	// Without this check a young city would show the change since its first record as the change of the whole period.
	if (!history.ReachesBack(series, daysAgo)) return std::nullopt;
	const std::optional<float> before = history.At(series, daysAgo + 1);
	const std::optional<float> day = history.At(series, daysAgo);
	const std::optional<float> after = history.At(series, daysAgo - 1);
	if (!before || !day || !after) return std::nullopt;
	// The population is recorded about once a month, so at most one of three days in a row falls on a point, where the
	// game's answer jumps (see At). The middle value of the three is never that jump.
	return std::max(std::min(*before, *day), std::min(std::max(*before, *day), *after));
}
