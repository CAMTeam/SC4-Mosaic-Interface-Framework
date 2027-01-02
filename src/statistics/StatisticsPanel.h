// Draws the window of the graphs and the opinion polls with ImGui. It knows nothing of the game: tests/preview.cpp draws it
// without one.
#pragma once
#include "city/CityTexts.h"
#include "city/Places.h"
#include "core/Movable.h"
#include "imgui.h"
#include "statistics/StatisticsModel.h"

#include <map>

namespace Statistics
{
	// Everything that the window shows.
	struct Data
	{
		std::string pollsTitle;
		Polls polls;
		std::vector<Graph> graphs;          // in the order of the list
		std::vector<std::string> periods;   // the names
		uint32_t graph = 0;                 // the one that `values` belongs to
		Values values;
	};

	class Panel
	{
	public:
		static constexpr uint32_t kPollsPage = 0;   // a window of its own. No graph has this ID

		void Close() { open_ = false; }
		bool IsOpen() const { return open_; }
		void Show(uint32_t page) { page_ = page; open_ = true; }
		// What the player wants to see.
		uint32_t Page() const { return page_; }
		std::size_t Period() const { return period_; }

		void Draw(const Data& data, const City::Texts& texts, Population::NumberStyle style, const City::Room& room, float scale);

	private:
		// What the functions below share during one Draw.
		struct Frame
		{
			const Data& data;
			const City::Texts& texts;
			Population::NumberStyle style;
			float scale;
			ImDrawList* draw;
		};

		bool IsPolls() const { return page_ == kPollsPage; }
		void DrawHeader(Frame& frame, ImVec2 at, float width);
		void DrawGraphs(Frame& frame, ImVec2 at, ImVec2 size);
		void DrawList(Frame& frame, ImVec2 at, ImVec2 size);
		bool DrawEntry(Frame& frame, ImVec2 from, ImVec2 to, uint32_t page, const std::string& name);
		void DrawPolls(Frame& frame, ImVec2 at, ImVec2 size);
		void DrawPoll(Frame& frame, ImVec2 from, ImVec2 to, const Poll& poll);
		void DrawGraph(Frame& frame, ImVec2 at, ImVec2 size, const Graph& graph);
		void DrawPeriods(Frame& frame, ImVec2 at, float width);
		void DrawBars(Frame& frame, ImVec2 at, ImVec2 size, const Graph& graph);
		void DrawLines(Frame& frame, ImVec2 from, ImVec2 to, const Graph& graph, const Axis& axis, std::optional<std::size_t> pointed);
		void DrawLegend(Frame& frame, ImVec2 at, ImVec2 size, const Graph& graph, const Axis& axis, std::optional<std::size_t> pointed);
		std::vector<bool> ShownPlots(const Graph& graph) const;

		Movable& Window() { return IsPolls() ? pollsWindow_ : graphsWindow_; }

		Movable pollsWindow_, graphsWindow_;
		bool open_ = false;
		uint32_t page_ = kPollsPage;
		std::size_t period_ = 0;
		std::map<std::pair<uint32_t, std::size_t>, bool> isHidden_;   // lines that the player switched off: graph and plot
	};
}
