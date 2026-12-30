// Reads the population data the game keeps.
//
// The totals come from the residential simulator. Everything else comes from the history warehouse, where the game records
// the lines of its own graphs; the series used here are recorded by the game itself, not by another plugin.
// Sources, SimCity 4.exe 1.1.641 (disasm) and SimCity_1.dat:
//  * 0xAA1A2CCA total population: recorded at 0x007000F5.
//  * 0x0A4E2056 commercial jobs, 0x4A4E206B industrial jobs: recorded at 0x006A71C5 and 0x006A725A.
//  * 0x4A5E9485, 0xEA5E948A, 0x2A5E948E residents by wealth: first three lines of the graph "Jobs & Pop."
//    (exemplar 0x6534284A-0xCA4AD545-0x00000011, labels R-§, R-§§, R-§§§).
//  * 0xCA545CAB to 0xCA545CB3 population by age: lines of the graph "Population by Age" (exemplar ...-0x00000013, labels
//    1-10 to 81-90), recorded by the loop at 0x006F8120.
// The vtable slots of every method called here were compared with the executable: they match gzcom-dll.
// Confidence: probable. Not yet tested in game.

#include "population/PopulationReader.h"

#include "cIGZDate.h"
#include "cIGZString.h"
#include "cISC4City.h"
#include "cISC4HistoryWarehouse.h"
#include "cISC4ResidentialSimulator.h"
#include "cISC4Simulator.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

#include <cmath>
#include <iterator>

namespace
{
	using namespace Population;

	constexpr uint32_t kSeriesPopulation = 0xAA1A2CCA;
	constexpr uint32_t kSeriesCommercialJobs = 0x0A4E2056;
	constexpr uint32_t kSeriesIndustrialJobs = 0x4A4E206B;
	constexpr uint32_t kSeriesResidents[kWealthLevels] = { 0x4A5E9485, 0xEA5E948A, 0x2A5E948E };
	constexpr uint32_t kSeriesFirstAge = 0xCA545CAB;

	constexpr int32_t kMonth = 30;
	// Some series get a point once a month: look back a little more than that for the last one.
	constexpr int32_t kOldestPoint = 35;

	// LTEXT of data/SC4Mosaic_Locale_*, in the order of Population::Text.
	constexpr uint32_t kTextGroup = 0x7B14C2E0;
	constexpr uint32_t kTextInstances[] = {
		0x5E0C91A7, 0xD3482F16, 0x18B7E45D, 0xA96F03C8, 0x42DA7B31, 0xF7056E92, 0x8C31D94B, 0x2BE8504F, 0xE41F76A3,
		0x6795BC0E, 0xB05A28D7, 0x0F63E19C, 0xC28E4D75, 0x39F1A602, 0x94D70B5A, 0x71264CEF, 0xDAB9835B };
	static_assert(std::size(kTextInstances) == static_cast<std::size_t>(Text::Count));

	std::optional<int32_t> Rounded(const std::optional<float>& value)
	{
		if (!value || !std::isfinite(*value)) return std::nullopt;
		return static_cast<int32_t>(std::lround(*value));
	}
}

std::optional<float> Population::Reader::ReadHistory(cISC4HistoryWarehouse& history, cIGZDate& today, uint32_t series, int32_t daysAgo)
{
	// GetPoint (0x00476490) fails when the series has no point for that day.
	day_->Copy(today);
	*day_ -= daysAgo;
	for (int32_t back = 0; back <= kOldestPoint; ++back)
	{
		float value = 0.0f;
		if (history.GetPoint(series, *day_, value)) return value;
		*day_ -= 1;
	}
	return std::nullopt;
}

bool Population::Reader::Read(cISC4City& city, Data& data)
{
	cISC4Simulator* const simulator = city.GetSimulator();
	cIGZDate* const today = simulator ? simulator->GetSimDate() : nullptr;
	cISC4ResidentialSimulator* const residential = city.GetResidentialSimulator();
	cISC4HistoryWarehouse* const history = city.GetHistoryWarehouse();
	if (!today || !residential || !history) return false;
	// gzcom-dll declares Clone as bool, but the game's (0x00912E9F) returns nothing: look at the date instead.
	if (!day_) today->Clone(day_.AsPPObj());
	if (!day_) return false;

	data = {};
	data.population = residential->GetPopulation();
	data.educationQuotient = residential->GetGlobalEQ();
	data.healthQuotient = residential->GetGlobalHQ();
	data.lifeExpectancy = residential->GetGlobalLE();
	data.populationMonthAgo = Rounded(ReadHistory(*history, *today, kSeriesPopulation, kMonth));
	data.commercialJobs = Rounded(ReadHistory(*history, *today, kSeriesCommercialJobs, 0));
	data.industrialJobs = Rounded(ReadHistory(*history, *today, kSeriesIndustrialJobs, 0));
	for (std::size_t n = 0; n < kWealthLevels; ++n)
		data.residents[n] = Rounded(ReadHistory(*history, *today, kSeriesResidents[n], 0));
	for (std::size_t n = 0; n < kAgeGroups; ++n)
		data.ages[n] = ReadHistory(*history, *today, kSeriesFirstAge + static_cast<uint32_t>(n), 0);
	return true;
}

Population::Texts Population::LoadTexts()
{
	Texts texts = EnglishTexts();
	for (std::size_t n = 0; n < texts.size(); ++n)
	{
		cRZAutoRefCount<cIGZString> text;
		if (StringResourceManager::GetLocalizedString(StringResourceKey(kTextGroup, kTextInstances[n]), text) && text && text->Strlen() > 0)
			texts[n].assign(text->ToChar(), text->Strlen());
	}
	return texts;
}
