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
		// The values of a graph for one of the Periods(). The game keeps its history in lists and looks for each value from
		// their beginning, so an old city takes time: read a part in every frame, until ContinueGraph returns true.
		// The graph must stay where it is until then.
		void StartGraph(const Graph& graph, std::size_t period);
		bool ContinueGraph(cISC4City& city, uint32_t milliseconds);
		Values TakeGraph();

	private:
		struct PollSource
		{
			uint32_t series = 0;
			std::vector<float> curve;
		};
		std::array<PollSource, kPolls> polls_;
		const Graph* graph_ = nullptr;   // the one that is being read
		std::size_t period_ = 0;
		Values values_;
	};

	// The day of the city, counted from a fixed one. 0 without a city.
	uint32_t Today(cISC4City& city);
}
