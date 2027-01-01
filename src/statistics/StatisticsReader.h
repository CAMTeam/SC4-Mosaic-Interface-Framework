// Reads the graphs and the opinion polls from the files and the history of the game.
#pragma once
#include "statistics/StatisticsPanel.h"

class cISC4City;

namespace Statistics
{
	// What does not change while a city is open: names, colours and sources.
	class Reader
	{
	public:
		void Load(Data& data);
		// Returns false when the city has no history to read.
		bool ReadPolls(cISC4City& city, Data& data) const;
		// The values of the graph `id` for one of the Periods().
		bool ReadGraph(cISC4City& city, uint32_t id, std::size_t period, Data& data) const;

	private:
		struct PollSource
		{
			uint32_t series = 0;
			std::vector<float> curve;
		};
		std::array<PollSource, kPolls> polls_;
	};

	// The day of the city, counted from a fixed one. 0 without a city.
	uint32_t Today(cISC4City& city);
}
