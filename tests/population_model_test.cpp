// Tests of src/population/PopulationModel.cpp. Build: g++ -std=c++20 -Isrc tests/population_model_test.cpp
// src/population/PopulationModel.cpp

#include "population/PopulationModel.h"

#include <cmath>
#include <cstdio>

using namespace Population;

namespace
{
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		if (ok) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	const Row& Find(const View& view, Text label)
	{
		for (const Row& row : view.rows) if (row.label == label) return row;
		static const Row none{ Text::Count, "missing row", Tone::Normal };
		return none;
	}

	Data City()
	{
		Data data;
		data.population = 70462;
		data.populationMonthAgo = 70000;
		data.residents = { 40000, 25000, 5462 };
		data.commercialJobs = 21000;
		data.industrialJobs = 18898;
		data.educationQuotient = 96.4f;
		data.healthQuotient = 88.6f;
		data.lifeExpectancy = 71.5f;
		for (std::size_t n = 0; n < kAgeGroups; ++n) data.ages[n] = 100.0f;
		return data;
	}

	void TestNumbers()
	{
		Check(FormatNumber(0, ',') == "0", "zero");
		Check(FormatNumber(999, ',') == "999", "three digits have no separator");
		Check(FormatNumber(1000, ',') == "1,000", "four digits");
		Check(FormatNumber(1234567, '.') == "1.234.567", "other separator");
		Check(FormatNumber(-2521, ',') == "-2,521", "negative");
		Check(FormatNumber(-100, ',') == "-100", "negative with three digits");
	}

	void TestRows()
	{
		const View view = BuildView(City(), ',');
		Check(view.rows.size() == 10, "every row is there");
		Check(Find(view, Text::Total).value == "70,462" && Find(view, Text::Total).tone == Tone::Strong, "total");
		Check(Find(view, Text::Change).value == "+462" && Find(view, Text::Change).tone == Tone::Good, "growth");
		Check(Find(view, Text::HighWealth).value == "5,462", "high wealth");
		Check(Find(view, Text::Education).value == "96", "education is rounded");
		Check(Find(view, Text::Health).value == "89", "health is rounded");
	}

	void TestChange()
	{
		Data data = City();
		data.populationMonthAgo = 72983;
		Check(Find(BuildView(data, ','), Text::Change).value == "-2,521", "loss");
		Check(Find(BuildView(data, ','), Text::Change).tone == Tone::Bad, "loss is bad");
		data.populationMonthAgo = data.population;
		Check(Find(BuildView(data, ','), Text::Change).value == "0", "no change has no sign");
		Check(Find(BuildView(data, ','), Text::Change).tone == Tone::Normal, "no change is neutral");
	}

	void TestNewCity()
	{
		const View view = BuildView(Data{}, ',');
		Check(Find(view, Text::Total).value == "0", "empty city");
		Check(Find(view, Text::Change).value == "-", "no change known");
		Check(Find(view, Text::CommercialJobs).value == "-", "unknown jobs are not shown as 0");
		Check(view.ages.empty(), "no age chart");
	}

	void TestAges()
	{
		const View view = BuildView(City(), ',');
		Check(view.ages.size() == 4, "four parts");
		double sum = 0.0;
		for (const AgeShare& age : view.ages) sum += age.share;
		Check(std::fabs(sum - 1.0) < 1e-9, "the parts add up to 1");
		// Nine equal groups: 1 + 1 + 4 + 3.
		Check(view.ages[0].label == Text::Children && std::fabs(view.ages[0].share - 1.0 / 9.0) < 1e-9, "children");
		Check(view.ages[2].label == Text::Adults && std::fabs(view.ages[2].share - 4.0 / 9.0) < 1e-9, "adults");
		Check(view.ages[3].percent == "33.3 %", "percent text");

		Data data = City();
		data.ages[4].reset();
		Check(BuildView(data, ',').ages.empty(), "one missing group hides the chart");
		data = City();
		data.ages[4] = std::nanf("");
		Check(BuildView(data, ',').ages.empty(), "a broken number hides the chart");
		data = City();
		for (auto& age : data.ages) age = 0.0f;
		Check(BuildView(data, ',').ages.empty(), "all zero hides the chart");
	}
}

int main()
{
	TestNumbers();
	TestRows();
	TestChange();
	TestNewCity();
	TestAges();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
