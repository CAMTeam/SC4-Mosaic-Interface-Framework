#include "population/PopulationModel.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
	using namespace Population;

	const char* const kMissing = "-";

	struct AgeRange
	{
		Text label;
		std::size_t first;
		std::size_t last;
	};

	// How the nine groups of the game are put together.
	constexpr AgeRange kAgeRanges[] = {
		{ Text::Children, 0, 0 },   // 1-10
		{ Text::Teens, 1, 1 },      // 11-20
		{ Text::Adults, 2, 5 },     // 21-60
		{ Text::Seniors, 6, 8 },    // 61-90
	};

	std::string FormatDecimal(double value, int decimals, const char* suffix)
	{
		if (!std::isfinite(value)) return kMissing;
		char text[48];
		std::snprintf(text, sizeof(text), "%.*f%s", decimals, value, suffix);
		return text;
	}

	Row NumberRow(Text label, const std::optional<int32_t>& value, char separator)
	{
		return { label, value ? FormatNumber(*value, separator) : kMissing, Tone::Normal };
	}

	Row ChangeRow(const Data& data, char separator)
	{
		if (!data.populationMonthAgo) return { Text::Change, kMissing, Tone::Normal };
		const int64_t change = static_cast<int64_t>(data.population) - *data.populationMonthAgo;
		const Tone tone = change > 0 ? Tone::Good : change < 0 ? Tone::Bad : Tone::Normal;
		return { Text::Change, (change > 0 ? "+" : "") + FormatNumber(change, separator), tone };
	}

	std::vector<AgeShare> BuildAges(const Data& data)
	{
		double total = 0.0;
		for (const std::optional<float>& group : data.ages)
		{
			// A chart with a hole would be wrong for every group: show none.
			if (!group || !std::isfinite(*group) || *group < 0.0f) return {};
			total += *group;
		}
		if (total <= 0.0) return {};

		std::vector<AgeShare> ages;
		for (const AgeRange& range : kAgeRanges)
		{
			double sum = 0.0;
			for (std::size_t group = range.first; group <= range.last; ++group) sum += *data.ages[group];
			ages.push_back({ range.label, sum / total, FormatDecimal(sum / total * 100.0, 1, " %") });
		}
		return ages;
	}
}

std::string Population::FormatNumber(int64_t value, char separator)
{
	std::string digits = std::to_string(std::llabs(value));
	for (std::size_t at = digits.size(); at > 3; at -= 3) digits.insert(at - 3, 1, separator);
	return value < 0 ? "-" + digits : digits;
}

View Population::BuildView(const Data& data, char separator)
{
	View view;
	view.rows = {
		{ Text::Total, FormatNumber(data.population, separator), Tone::Strong },
		ChangeRow(data, separator),
		NumberRow(Text::LowWealth, data.residents[0], separator),
		NumberRow(Text::MediumWealth, data.residents[1], separator),
		NumberRow(Text::HighWealth, data.residents[2], separator),
		NumberRow(Text::CommercialJobs, data.commercialJobs, separator),
		NumberRow(Text::IndustrialJobs, data.industrialJobs, separator),
		{ Text::Education, FormatDecimal(data.educationQuotient, 0, ""), Tone::Normal },
		{ Text::Health, FormatDecimal(data.healthQuotient, 0, ""), Tone::Normal },
		{ Text::LifeExpectancy, FormatDecimal(data.lifeExpectancy, 0, ""), Tone::Normal },
	};
	view.ages = BuildAges(data);
	return view;
}

Texts Population::EnglishTexts()
{
	return { "Population", "Population", "Low wealth", "Medium wealth", "High wealth", "Change in 30 days",
		"Commercial jobs", "Industrial jobs", "Education (EQ)", "Health (HQ)", "Life expectancy (years)",
		"Age distribution", "Children (1-10)", "Teens (11-20)", "Adults (21-60)", "Seniors (61-90)",
		"No age data recorded yet" };
}
