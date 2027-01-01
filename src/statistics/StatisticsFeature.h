// The window of the graphs and the opinion polls in the game.
#pragma once
#include "statistics/StatisticsReader.h"

namespace Statistics
{
	class Feature
	{
	public:
		// nullptr when no city is open.
		void SetCity(cISC4City* city);
		void TogglePolls();
		// Opens the graph that was seen last.
		void ToggleGraphs();
		void Close() { panel_.Close(); }
		bool IsOpen() const { return panel_.IsOpen(); }
		void Render(const City::Texts& texts, Population::NumberStyle style, float reserved, float bottom, float scale);
		// Reads what the window shows. Call outside of drawing.
		void Work(cISC4City& city);

	private:
		bool ShowsPolls() const;
		uint32_t FirstGraph() const { return data_.graphs.empty() ? kNoGraph : data_.graphs.front().id; }

		static constexpr uint32_t kNoGraph = 0xFFFFFFFF;
		Panel panel_;
		Reader reader_;
		Data data_;
		bool isLoaded_ = false;
		bool wantsGraph_ = false;    // opened before the graphs were loaded
		uint32_t lastGraph_ = kNoGraph;
		bool isReading_ = false;     // a graph, for some frames
		uint32_t readDay_ = 0;       // of the city. 0: nothing read
		uint32_t readPage_ = 0;
		std::size_t readPeriod_ = 0;
	};
}
