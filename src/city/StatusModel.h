// What the bar at the bottom shows, computed from plain numbers. No game and no ImGui here, so the tests can run it.
#pragma once
#include "population/PopulationModel.h"

#include <array>
#include <cstdint>
#include <string>

namespace City
{
	// The sum over the kinds of demand of one letter of RCI.
	struct Demand
	{
		float value = 0.0f;
		float largest = 0.0f;    // the most it can be: above 0
		float smallest = 0.0f;   // the least it can be: below 0
	};

	enum class Speed { Paused, Slow, Medium, Fast };

	struct StatusData
	{
		std::string cityName;
		std::string date;
		bool founded = false;
		Speed speed = Speed::Paused;
		int64_t funds = 0;
		int64_t monthlyBalance = 0;
		int32_t population = 0;
		int32_t mayorRating = 0;           // -100 to 100
		std::array<Demand, 3> demands;     // residential, commercial, industrial
	};

	struct Status
	{
		std::string cityName;
		std::string date;
		bool founded = false;
		Speed speed = Speed::Paused;
		std::string funds;
		bool fundsAreNegative = false;
		std::string balance;
		bool balanceIsNegative = false;
		std::string population;
		std::string rating;
		std::array<float, 3> demandBars{};      // -1 to 1
		std::array<std::string, 3> demands;
	};

	struct RegionData
	{
		std::string name;
		int32_t cities = 0;
		int64_t population = 0, commercialJobs = 0, industrialJobs = 0;
	};
	struct RegionStatus
	{
		std::string name;
		std::string cities, population, commercialJobs, industrialJobs;
	};
	RegionStatus BuildStatus(const RegionData& data, Population::NumberStyle style);

	// A city in the region view. Without a founded city a new one can begin there.
	struct RegionalCityData
	{
		bool founded = false;
		std::string name, mayor;
		int64_t funds = 0;
		int32_t residents = 0, commercialJobs = 0, industrialJobs = 0;
		int32_t mayorRating = 0;   // -100 to 100
		int32_t difficulty = 0;    // 0 easy, 1 medium, 2 hard
	};
	struct RegionalCity
	{
		bool founded = false;
		std::string name, mayor, funds, residents, commercialJobs, industrialJobs, rating;
		bool fundsAreNegative = false;
		int32_t difficulty = 0;
	};
	RegionalCity BuildCity(const RegionalCityData& data, Population::NumberStyle style);

	// The height of a bar of the game's own RCI meter, -1 to 1.
	float DemandBar(const Demand& demand);
	Status BuildStatus(const StatusData& data, Population::NumberStyle style);
}
