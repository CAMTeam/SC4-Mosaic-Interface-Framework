// Tests of src/population/PopulationModel.cpp and PopulationHistory.cpp. Build: g++ -std=c++20 -Isrc tests/population_model_test.cpp
// src/population/PopulationModel.cpp src/population/PopulationHistory.cpp

#include "population/PopulationHistory.h"
#include "population/PopulationModel.h"

#include <cmath>
#include <cstdio>
#include <vector>

using namespace Population;

namespace
{
	constexpr NumberStyle kEnglish{ ',', '.' };
	constexpr NumberStyle kItalian{ '.', ',' };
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
		Check(FormatNumber(0, kEnglish) == "0", "zero");
		Check(FormatNumber(999, kEnglish) == "999", "three digits have no separator");
		Check(FormatNumber(1000, kEnglish) == "1,000", "four digits");
		Check(FormatNumber(1234567, kItalian) == "1.234.567", "other separator");
		Check(FormatNumber(-2521, kEnglish) == "-2,521", "negative");
		Check(FormatNumber(-100, kEnglish) == "-100", "negative with three digits");
	}

	void TestRows()
	{
		const View view = BuildView(City(), kEnglish);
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
		Check(Find(BuildView(data, kEnglish), Text::Change).value == "-2,521", "loss");
		Check(Find(BuildView(data, kEnglish), Text::Change).tone == Tone::Bad, "loss is bad");
		data.populationMonthAgo = data.population;
		Check(Find(BuildView(data, kEnglish), Text::Change).value == "0", "no change has no sign");
		Check(Find(BuildView(data, kEnglish), Text::Change).tone == Tone::Normal, "no change is neutral");
	}

	void TestNewCity()
	{
		const View view = BuildView(Data{}, kEnglish);
		Check(Find(view, Text::Total).value == "0", "empty city");
		Check(Find(view, Text::Change).value == "-", "no change known");
		Check(Find(view, Text::CommercialJobs).value == "-", "unknown jobs are not shown as 0");
		Check(view.ages.empty(), "no age chart");
	}

	void TestAges()
	{
		const View view = BuildView(City(), kEnglish);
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
		Check(BuildView(data, kEnglish).ages.empty(), "one missing group hides the chart");
		data = City();
		data.ages[4] = std::nanf("");
		Check(BuildView(data, kEnglish).ages.empty(), "a broken number hides the chart");
		data = City();
		for (auto& age : data.ages) age = 0.0f;
		Check(BuildView(data, kEnglish).ages.empty(), "all zero hides the chart");
	}

	void TestNumberStyle()
	{
		const auto is = [](NumberStyle style, char thousands, char decimal) { return style.thousands == thousands && style.decimal == decimal; };
		Check(is(ChooseNumberStyle(L',', L'.'), ',', '.'), "English separators");
		Check(is(ChooseNumberStyle(L'.', L','), '.', ','), "Italian separators");
		Check(is(ChooseNumberStyle(0x202F, L','), ' ', ','), "French narrow space");
		Check(is(ChooseNumberStyle(0x2019, L'.'), ',', '.'), "a Swiss apostrophe outside ASCII");
		Check(is(ChooseNumberStyle(L',', L','), '.', ','), "the two are never the same");
		Check(is(ChooseNumberStyle(0, 0), ',', '.'), "Windows gives nothing");
		Check(BuildView(City(), kItalian).ages[3].percent == "33,3 %", "the percentages follow the style too");
	}

	// Behaves like the game's GetPoint and GetCount (0x00476490 and 0x00476160, run in an emulator with these points).
	class FakeHistory final : public HistorySource
	{
	public:
		struct Point { int32_t day; float value; };
		FakeHistory(int32_t today, std::vector<Point> points) : today_(today), points_(std::move(points)) {}

		std::optional<float> At(uint32_t, int32_t daysAgo) override
		{
			const int32_t day = today_ - daysAgo;
			if (points_.empty()) return std::nullopt;
			if (day <= points_.front().day) return points_.front().value;
			if (day >= points_.back().day) return points_.back().value;
			std::size_t next = 1;
			while (points_[next].day < day) ++next;
			const Point& a = points_[next - 1];
			const Point& b = points_[next];
			// The fit at the middle of three evenly spaced points is their mean.
			if (b.day == day) return (a.value + b.value + points_[next + 1].value) / 3.0f;
			return a.value + (b.value - a.value) * static_cast<float>(day - a.day) / static_cast<float>(b.day - a.day);
		}

		bool ReachesBack(uint32_t, int32_t daysAgo) override
		{
			return points_.size() > 1 && points_.front().day <= today_ - daysAgo;
		}

	private:
		int32_t today_;
		std::vector<Point> points_;
	};

	std::optional<float> MonthAgo(int32_t today, std::vector<FakeHistory::Point> points)
	{
		FakeHistory history(today, std::move(points));
		return PastValue(history, 0, 30);
	}

	void TestStepsBack()
	{
		FakeHistory history(1000, { { 400, 1.0f }, { 700, 2.0f }, { 1000, 3.0f } });
		Check(StepsBack(history, 0, 60, 30) == 20 && StepsBack(history, 0, 12, 30) == 12, "as far as the history goes");
		FakeHistory none(1000, {});
		Check(StepsBack(none, 0, 60, 30) == 0 && StepsBack(history, 0, 0, 30) == 0, "only today");
	}

	void TestPastValue()
	{
		const std::vector<FakeHistory::Point> points = { { 1000, 1000.0f }, { 1030, 1000.0f }, { 1060, 4000.0f } };
		Check(!MonthAgo(1060, {}), "no history");
		Check(!MonthAgo(1010, { { 1000, 1000.0f } }), "a city younger than a month");
		Check(!MonthAgo(1029, { { 1000, 1000.0f }, { 1015, 2000.0f } }), "history that does not reach back");
		Check(MonthAgo(1075, points) == 2500.0f, "between two points");
		Check(MonthAgo(1200, points) == 4000.0f, "after the last point");
		// On these days one of the three values read is the jump to 2000. The line then grows by 100 a day, and the answer
		// may be one day off it.
		for (const int32_t today : { 1059, 1060, 1061 })
		{
			const std::optional<float> value = MonthAgo(today, points);
			Check(value && *value >= 1000.0f && *value <= 1200.0f, "no jump on or next to a recorded point");
		}
	}
}

int main()
{
	TestStepsBack();
	TestNumbers();
	TestRows();
	TestChange();
	TestNewCity();
	TestAges();
	TestNumberStyle();
	TestPastValue();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
