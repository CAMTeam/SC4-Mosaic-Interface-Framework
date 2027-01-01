// The texts of the city interface. English is built in and is used when the locale files are not installed.
#pragma once
#include <array>
#include <cstddef>
#include <string>

namespace City
{
	enum class Text : std::size_t
	{
#define CITY_TEXT(name, instance, english) name,
#include "city/CityTexts.def"
#undef CITY_TEXT
		Count
	};

	using Texts = std::array<std::string, static_cast<std::size_t>(Text::Count)>;

	Texts EnglishTexts();

	inline const std::string& Get(const Texts& texts, Text id) { return texts[static_cast<std::size_t>(id)]; }
}
