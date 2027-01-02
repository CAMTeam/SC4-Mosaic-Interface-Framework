// Tests of src/statistics/StatisticsModel.cpp. Build: see the "windows" job of .github/workflows/tests.yml.

#include "statistics/StatisticsModel.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace Statistics;

namespace
{
	constexpr Population::NumberStyle kItalian{ '.', ',' };
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		if (ok) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	bool IsNear(float a, float b) { return std::fabs(a - b) < 0.001f * std::max(1.0f, std::fabs(b)); }

	void TestOrder()
	{
		Check(OrderOf({ { 0x08 }, { 0x11 }, { 0x01 } }) == std::vector<uint32_t>{ 0x11, 0x01, 0x08 }, "the order of the themes");
		Check(OrderOf({ { 0x30 }, { 0x09, true }, { 0x08 } }) == std::vector<uint32_t>{ 0x08 }, "no button in the original, no graph here");
		const auto cell = [](uint32_t id, uint32_t column, uint32_t row) { Place place{ id }; place.cell = { column, row }; return place; };
		Check(OrderOf({ cell(0x1E, 0, 8), { 0x11 }, cell(0x0C, 2, 0), cell(0x0E, 0, 1), cell(0x01, 1, 0) }) ==
			std::vector<uint32_t>{ 0x0E, 0x01, 0x0C, 0x1E, 0x11 }, "cells: page, column, row, and then what has none");
	}

	void TestCombined()
	{
		Plot plot;
		plot.scale = 0.1f;
		Check(IsNear(*Combined(plot, 90.0f, 5.0f), 9.0f), "only the first source");
		plot.scale = 1.0f;
		const auto with = [&](Combine combine, float a, float b) { plot.combine = combine; return *Combined(plot, a, b); };
		Check(IsNear(with(Combine::Add, 6, 2), 8) && IsNear(with(Combine::Subtract, 6, 2), 4) && IsNear(with(Combine::Multiply, 6, 2), 12), "sums");
		Check(IsNear(with(Combine::Divide, 6, 2), 3) && IsNear(with(Combine::Divide, 6, 0), 0), "a division by zero");
		Check(!Combined(plot, std::nullopt, 2.0f), "no history");
	}

	void TestAxis()
	{
		Graph graph;
		Values values;
		values.plots = { { 120.0f, std::nullopt, 870.0f }, { 9000.0f } };
		Axis axis = AxisOf(graph, values, { true, false });
		Check(IsNear(axis.lowest, 0) && IsNear(axis.highest, 1000) && IsNear(axis.step, 200), "round numbers, without the hidden plot");
		values.plots = { { -130.0f, 40.0f } };
		axis = AxisOf(graph, values, { true });
		Check(IsNear(axis.lowest, -150) && IsNear(axis.highest, 50) && IsNear(axis.step, 50), "below zero");
		graph.lowest = 0.0f; graph.highest = 200.0f; graph.step = 50.0f;
		axis = AxisOf(graph, values, { true });
		Check(IsNear(axis.lowest, 0) && IsNear(axis.highest, 200) && IsNear(axis.step, 50), "the axis of the exemplar");
		graph.step = 1.0f;
		Check(AxisOf(graph, values, { true }).step > 10.0f, "not too many lines");
		axis = AxisOf({}, {}, {});
		Check(axis.highest > axis.lowest && axis.step > 0.0f, "no values");
	}

	void TestLength()
	{
		Plot plot;
		const Axis axis{ -100.0f, 100.0f, 50.0f };
		Check(IsNear(LengthOf(plot, axis, 50), 0.75f) && IsNear(LengthOf(plot, axis, 999), 1.0f), "a bar");
		plot.combine = Combine::Squeeze;
		Check(IsNear(LengthOf(plot, axis, 0), 0.5f) && IsNear(LengthOf(plot, axis, 100), 1.0f) && IsNear(LengthOf(plot, axis, -100), 0.0f), "ends");
		Check(IsNear(LengthOf(plot, axis, 10), 0.5f + 0.15f), "half of the logarithm, half of the value");
		plot.scale = 0.5f;
		Check(IsNear(LengthOf(plot, axis, 50), 0.75f), "the factor comes last");
	}

	void TestTexts()
	{
		Check(Format(12345.4f, 100.0f, kItalian) == "12.345" && Format(7.25f, 0.5f, kItalian) == "7,3" && Format(-0.4f, 0.1f, kItalian) == "-0,4", "numbers");
		Check(Format(1.05f, 0.02f, kItalian) == "1,05", "two decimals");
	}

	void TestColours()
	{
		Check(EasyToSee(0xFFCC00, false) == 0xFFCC00, "a light colour stays");
		const uint32_t black = EasyToSee(0x000000, false);
		Check((black & 0xFF) > 100 && (black >> 16) == (black & 0xFF), "black becomes grey");
		const uint32_t blue = EasyToSee(0x040180, false);
		Check((blue & 0xFF) > (blue >> 16), "dark blue stays blue");
		Check(EasyToSee(0x040180, true) == 0x040180 && EasyToSee(0x000000, true) == 0, "dark colours stay on a light window");
		Check((EasyToSee(0x00FF00, true) >> 8 & 0xFF) < 180, "a strong green too");
		Check((EasyToSee(0x10FF60, true) >> 8 & 0xFF) > (EasyToSee(0x00D048, true) >> 8 & 0xFF) + 8, "two greens stay different");
		const uint32_t yellow = EasyToSee(0xFFEE00, true);
		Check((yellow >> 16) < 200 && (yellow >> 16) > 100 && (yellow & 0xFF) == 0, "yellow becomes darker and stays yellow");
	}

	void TestAdvice()
	{
		Check(AdviceOf("Traffic|Represents the roads.") == "Represents the roads." && AdviceOf("Traffic| Represents") == "Represents", "without the title");
		Check(AdviceOf("No title") == "No title" && AdviceOf("Traffic|").empty(), "no title, no advice");
	}

	void TestScore()
	{
		const float curve[] = { 0, 1, 50, 0.5f, 100, 0 };
		Check(IsNear(*ScoreOf(curve, 25.0f), 0.75f) && IsNear(*ScoreOf(curve, -5.0f), 1.0f) && IsNear(*ScoreOf(curve, 900.0f), 0.0f), "between and outside of the points");
		Check(IsNear(*ScoreOf(curve, 50.0f), 0.5f), "on a point");
		Check(!ScoreOf({}, 1.0f) && !ScoreOf(curve, std::nullopt), "nothing to read");
	}
}

int main()
{
	TestOrder();
	TestCombined();
	TestAxis();
	TestLength();
	TestTexts();
	TestColours();
	TestAdvice();
	TestScore();
	Check(Periods().size() == 6, "six periods");
	if (failures == 0) std::puts("all checks passed");
	return failures == 0 ? 0 : 1;
}
