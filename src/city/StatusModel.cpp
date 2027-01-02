#include "city/StatusModel.h"

#include <algorithm>
#include <cmath>

namespace
{
	using namespace City;

	// The meter's own curve (0x007A9580): half logarithmic, so that a small demand can be seen, and half in proportion.
	float Fraction(float value, float limit)
	{
		if (!(value > 1.0f) || !(limit > 1.0f)) return 0.0f;   // also for NaN; the logarithm of 1 is 0
		const float part = std::min(value / limit, 1.0f);
		const float logarithmic = std::min(std::log(value) / std::log(limit), 1.0f);
		return (part + logarithmic) * 0.5f;
	}

	std::string Money(int64_t amount, bool showPlus, Population::NumberStyle style)
	{
		const std::string sign = amount < 0 ? "-" : showPlus && amount > 0 ? "+" : "";
		return sign + "\xC2\xA7" + Population::FormatNumber(amount < 0 ? -amount : amount, style);   // the sign of Simoleons
	}

	// The game's meter also counts the rating from -100 (0x007E859A).
	std::string Rating(int32_t rating) { return std::to_string((std::clamp(rating, -100, 100) + 100) / 2) + " %"; }

	std::string Signed(float value, Population::NumberStyle style)
	{
		const int64_t rounded = std::isfinite(value) ? std::llround(value) : 0;
		return (rounded > 0 ? "+" : "") + Population::FormatNumber(rounded, style);
	}
}

float City::DemandBar(const Demand& demand)
{
	return demand.value >= 0.0f ? Fraction(demand.value, demand.largest) : -Fraction(-demand.value, -demand.smallest);
}

Status City::BuildStatus(const StatusData& data, Population::NumberStyle style)
{
	Status status;
	status.cityName = data.cityName;
	status.date = data.date;
	status.founded = data.founded;
	status.speed = data.speed;
	status.funds = Money(data.funds, false, style);
	status.fundsAreNegative = data.funds < 0;
	status.balance = Money(data.monthlyBalance, true, style);
	status.balanceIsNegative = data.monthlyBalance < 0;
	status.population = Population::FormatNumber(data.population, style);
	status.rating = Rating(data.mayorRating);
	for (std::size_t n = 0; n < data.demands.size(); ++n)
	{
		status.demandBars[n] = DemandBar(data.demands[n]);
		status.demands[n] = Signed(data.demands[n].value, style);
	}
	return status;
}

RegionStatus City::BuildStatus(const RegionData& data, Population::NumberStyle style)
{
	const auto number = [style](int64_t value) { return Population::FormatNumber(value, style); };
	return { data.name, number(data.cities), number(data.population), number(data.commercialJobs), number(data.industrialJobs) };
}

RegionalCity City::BuildCity(const RegionalCityData& data, Population::NumberStyle style)
{
	RegionalCity city;
	city.founded = data.founded;
	if (!data.founded) return city;
	city.name = data.name;
	city.mayor = data.mayor;
	city.funds = Money(data.funds, false, style);
	city.fundsAreNegative = data.funds < 0;
	city.residents = Population::FormatNumber(data.residents, style);
	city.commercialJobs = Population::FormatNumber(data.commercialJobs, style);
	city.industrialJobs = Population::FormatNumber(data.industrialJobs, style);
	city.rating = Rating(data.mayorRating);
	city.difficulty = std::clamp(data.difficulty, 0, 2);
	return city;
}
