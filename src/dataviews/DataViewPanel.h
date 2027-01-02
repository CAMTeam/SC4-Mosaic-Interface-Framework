// Draws the list of the data views and the legend with ImGui. It knows nothing of the game: tests/preview.cpp draws it
// without one.
#pragma once
#include "city/Places.h"
#include "city/CityTexts.h"
#include "core/Movable.h"
#include "dataviews/DataViewModel.h"
#include "imgui.h"

#include <set>

namespace DataViews
{
	struct Data
	{
		std::vector<DataView> views;
		std::string off, traffic, desirability;   // texts of the original
	};

	class Panel
	{
	public:
		void Toggle() { open_ ? Close() : void(open_ = true); }
		// The city looks normal again.
		void Close() { open_ = false; mode_ = 0; }
		bool IsOpen() const { return open_; }
		// The data view that the player chose. 0: none.
		uint32_t Mode() const { return mode_; }
		// The game chose another one, or turned it off: 0.
		void Follow(uint32_t mode) { mode_ = mode; open_ = open_ || mode != 0; }

		// `isMapOpen`: the window with the map. True when the player wants to open or close it.
		bool Draw(const Data& data, const City::Texts& texts, bool isMapOpen, const City::Column& column, float scale);

	private:
		struct Frame
		{
			const Data& data;
			const City::Texts& texts;
			float scale;
			ImDrawList* draw;
		};

		float ListHeight(const Data& data) const;
		void DrawHeader(Frame& frame, ImVec2 at, float width);
		void DrawList(Frame& frame, ImVec2 at, ImVec2 size);
		void DrawView(Frame& frame, ImVec2 from, ImVec2 to, uint32_t mode, const std::string& name, float indent);
		void DrawFolder(Frame& frame, ImVec2 from, ImVec2 to, Group group);
		void DrawLegend(Frame& frame, ImVec2 at, float width, const DataView& view);

		Movable movable_;
		bool open_ = false;
		uint32_t mode_ = 0;
		std::set<Group> openFolders_;
	};
}
