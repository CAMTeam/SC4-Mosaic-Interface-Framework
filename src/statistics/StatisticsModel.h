// The graphs and the opinion polls of the city, computed from plain numbers. No game and no ImGui here, so the tests can
// run it.
#pragma once
#include "population/PopulationModel.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace Statistics
{
	// How the two sources of a line become one value. The numbers are those of the exemplars (0x0076C54C). Squeeze is for
	// bars and changes only their length.
	enum class Combine : uint32_t { First, Add, Subtract, Multiply, Divide, Squeeze };

	struct Plot
	{
		std::string name;
		uint32_t colour = 0;        // 0xRRGGBB
		uint32_t source = 0;        // series of the history of the city
		uint32_t secondSource = 0;
		Combine combine = Combine::First;
		float scale = 1.0f;
	};

	struct Graph
	{
		uint32_t id = 0;            // the instance of its exemplar
		std::string title;
		bool hasBars = false;       // the values of today; otherwise lines through the past
		std::vector<Plot> plots;
		std::optional<float> lowest, highest, step;   // of the axis; empty: from the values
	};

	// Where the graph is in the window of the original.
	struct Place
	{
		uint32_t id = 0;
		bool isHidden = false;                          // SC4SIM: merged into another graph
		std::optional<std::pair<uint32_t, uint32_t>> cell = std::nullopt;   // SC4SIM: column and row of its button
	};

	// The graphs to list, in order. The window of the original has a button for the 18 of Maxis; SC4SIM adds one for each
	// graph with a cell.
	std::vector<uint32_t> OrderOf(const std::vector<Place>& places);

	// The time that a graph shows: `steps` steps of `days` days until today. As the slider of the original (0x00B0DA50).
	struct Period
	{
		int32_t steps, days;
		uint32_t name;              // LTEXT of the game
	};
	std::span<const Period> Periods();

	struct Moment { uint32_t year = 0, month = 0; };

	// The values of a graph: for lines one of each moment, for bars only the one of today.
	struct Values
	{
		std::vector<Moment> moments;
		std::vector<std::vector<std::optional<float>>> plots;
	};

	std::optional<float> Combined(const Plot& plot, std::optional<float> first, std::optional<float> second);

	struct Axis { float lowest = 0.0f, highest = 1.0f, step = 1.0f; };
	// Room for the values of the plots that are shown, with round numbers.
	Axis AxisOf(const Graph& graph, const Values& values, const std::vector<bool>& isShown);

	// Where the end of a bar is between the two ends of the axis: 0 to 1.
	float LengthOf(const Plot& plot, const Axis& axis, float value);

	// The lines of the original are on light grey, those of MOSAIC on black: dark colours become lighter. On the light window of
	// a theme light colours become darker.
	uint32_t EasyToSee(uint32_t colour, bool onLight);

	std::string Format(float value, float step, Population::NumberStyle style);

	constexpr std::size_t kPolls = 6;
	struct Poll
	{
		std::string name;
		std::string advice;
		std::optional<float> score;      // 0 bad, 1 good
		std::optional<float> monthAgo;
	};
	using Polls = std::array<Poll, kPolls>;
	// The texts of the game have a title and the advice, with a bar between them.
	std::string AdviceOf(const std::string& text);

	// The score of a value: lines between the points x, y, x, y... of the exemplar (0x005F4250).
	std::optional<float> ScoreOf(std::span<const float> curve, std::optional<float> value);
}
