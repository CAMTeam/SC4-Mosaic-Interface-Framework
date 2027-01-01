// Tests of src/dataviews/DataViewModel.cpp. Build: see the "windows" job of .github/workflows/tests.yml.

#include "dataviews/DataViewModel.h"

#include <cstdio>

using namespace DataViews;

namespace
{
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		if (ok) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	void TestGroups()
	{
		Check(GroupOf(0x09) == Group::Traffic && GroupOf(0x4C) == Group::Traffic && GroupOf(0x55) == Group::Traffic, "traffic");
		Check(GroupOf(0x28) == Group::Desirability && GroupOf(0x3F) == Group::Desirability && GroupOf(0x14) == Group::Desirability, "desirability");
		Check(GroupOf(0x05) == Group::General && GroupOf(0x1E) == Group::General && GroupOf(0xC0) == Group::General, "the others, also of plugins");
	}

	void TestOrder()
	{
		std::vector<DataView> views;
		for (const uint32_t mode : { 0xC0u, 0x0Cu, 0x28u, 0x09u, 0x1Eu, 0x05u }) views.push_back({ mode, {}, {} });
		Sort(views);
		std::vector<uint32_t> modes;
		for (const DataView& view : views) modes.push_back(view.mode);
		Check(modes == std::vector<uint32_t>{ 0x05, 0x1E, 0x09, 0x28, 0x0C, 0xC0 }, "the original ones, then those of plugins");
	}

	void TestLegend()
	{
		const std::vector<LegendRow> rows = LegendOf({ 0x99FF0000, 0x99AA5500, 0x990000FF, 0, 0 }, { "Low", " ", "High", "", "" });
		Check(rows.size() == 3 && rows[0].colour == 0xFF0000 && rows[0].text == "Low" && rows[1].text.empty() && rows[2].text == "High", "nine places, three used");
		Check(LegendOf({ 0x99FF0000 }, {}).size() == 1 && LegendOf({}, {}).empty(), "lists of other lengths");
	}

	void TestName()
	{
		Check(NameOf("DataView: Moisture") == "Moisture" && NameOf("Moisture") == "Moisture" && NameOf("DataView: ") == "DataView: ", "the name of an exemplar");
	}
}

int main()
{
	TestGroups();
	TestOrder();
	TestLegend();
	TestName();
	if (failures == 0) std::puts("all checks passed");
	return failures == 0 ? 0 : 1;
}
