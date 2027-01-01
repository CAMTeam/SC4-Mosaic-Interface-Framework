// The data views: which ones there are and in what order. No game and no ImGui here, so the tests can run it.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace DataViews
{
	// Traffic and desirability have many data views each: they are in a folder, as in the original.
	enum class Group { General, Traffic, Desirability };

	struct LegendRow
	{
		uint32_t colour = 0;   // 0xRRGGBB
		std::string text;      // empty: between the colours above and below
	};

	struct DataView
	{
		uint32_t mode = 0;     // the instance of its exemplar without 0x4A0B6800
		std::string name;
		std::vector<LegendRow> legend;
	};

	Group GroupOf(uint32_t mode);

	// The order of the original first, then the ones of plugins.
	void Sort(std::vector<DataView>& views);

	// The colours and texts of an exemplar. The list of the exemplar always has room for nine.
	std::vector<LegendRow> LegendOf(const std::vector<uint32_t>& colours, const std::vector<std::string>& texts);

	// The name of an exemplar without "DataView: ".
	std::string NameOf(const std::string& exemplarName);
}
