// What the population panel shows, computed from plain numbers. No game and no ImGui here, so the tests can run it.
#pragma once
#include "population/PopulationTexts.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Population
{
	constexpr std::size_t kWealthLevels = 3;
	constexpr std::size_t kAgeGroups = 9;    // the game's own: 1-10, 11-20 ... 81-90

	// An empty value is one the game has not recorded yet, for example in a new city.
	struct Data
	{
		int32_t population = 0;
		std::optional<int32_t> populationMonthAgo;
		std::array<std::optional<int32_t>, kWealthLevels> residents;
		std::optional<int32_t> commercialJobs;
		std::optional<int32_t> industrialJobs;
		float educationQuotient = 0.0f;
		float healthQuotient = 0.0f;
		float lifeExpectancy = 0.0f;
		std::array<std::optional<float>, kAgeGroups> ages;
	};

	enum class Tone { Strong, Normal, Good, Bad };

	struct Row
	{
		Text label;
		std::string value;
		Tone tone;
	};

	struct AgeShare
	{
		Text label;
		double share;           // 0 to 1; the four shares add up to 1
		std::string percent;
	};

	struct View
	{
		std::vector<Row> rows;
		std::vector<AgeShare> ages;   // empty when the city has no age data yet
	};

	std::string FormatNumber(int64_t value, char separator);
	View BuildView(const Data& data, char separator);
}
