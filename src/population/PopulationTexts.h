// The texts of the population panel. English is built in and is used when the locale files are not installed.
#pragma once
#include <array>
#include <cstddef>
#include <string>

namespace Population
{
	enum class Text : std::size_t
	{
		Title, Total, LowWealth, MediumWealth, HighWealth, Change, CommercialJobs, IndustrialJobs,
		Education, Health, LifeExpectancy, AgeDistribution, Children, Teens, Adults, Seniors, NoAges, Count
	};

	using Texts = std::array<std::string, static_cast<std::size_t>(Text::Count)>;

	Texts EnglishTexts();

	inline const std::string& Get(const Texts& texts, Text id) { return texts[static_cast<std::size_t>(id)]; }
}
