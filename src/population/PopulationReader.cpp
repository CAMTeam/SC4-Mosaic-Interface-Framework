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
// The vtable slots used here were compared with the executable: they match gzcom-dll. Two return types do not:
// cIGZDate::Clone and cISC4ResidentialSimulator::GetGlobalLE, see below.
// Confidence: probable (disassembly, GetPoint and GetCount also run in an emulator). Not yet tested in game.

#include "population/PopulationReader.h"
#include "population/PopulationHistory.h"

#include "cIGZDate.h"
#include "cIGZString.h"
#include "cISC4City.h"
#include "cISC4HistoryWarehouse.h"
#include "cISC4ResidentialSimulator.h"
#include "cISC4Simulator.h"
#include "cRZAutoRefCount.h"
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
	constexpr int32_t kLongerThanAnyCity = 300 * 365;

	// LTEXT of data/SC4Mosaic_Locale_*, in the order of Population::Text.
	constexpr uint32_t kTextGroup = 0x55B8C902;
	constexpr uint32_t kTextInstances[] = {
		0x4DF8E033, 0xD4FCE5B9, 0xC6826FB3, 0x127AAD61, 0xB134AF53, 0xBD1C8737, 0x4C378811, 0x30C53A86, 0x03A1D370,
		0x4EEA244F, 0xF04FE9C1, 0xCA4CEF30, 0x0DE9FC75, 0xCD597A55, 0xE56796B2, 0x60144607, 0x3F2DF597 };
	static_assert(std::size(kTextInstances) == static_cast<std::size_t>(Text::Count));

	std::optional<int32_t> Rounded(const std::optional<float>& value)
	{
		if (!value || !std::isfinite(*value)) return std::nullopt;
		return static_cast<int32_t>(std::lround(*value));
	}

	// gzcom-dll declares Clone as bool, but the game's (0x00912E9F) returns nothing: look at the date instead.
	cRZAutoRefCount<cIGZDate> CopyOf(cIGZDate& date)
	{
		cRZAutoRefCount<cIGZDate> copy;
		date.Clone(copy.AsPPObj());
		return copy;
	}

	class GameHistory final : public HistorySource
	{
	public:
		GameHistory(cISC4HistoryWarehouse& warehouse, cIGZDate& today)
			: warehouse_(warehouse), today_(today), day_(CopyOf(today)), longAgo_(CopyOf(today))
		{
			if (longAgo_) *longAgo_ -= kLongerThanAnyCity;
		}

		bool IsReady() const { return day_ && longAgo_; }

		std::optional<float> At(uint32_t series, int32_t daysAgo) override
		{
			GoTo(daysAgo);
			float value = 0.0f;
			if (!warehouse_.GetPoint(series, *day_, value)) return std::nullopt;   // 0x00476490
			return value;
		}

		bool ReachesBack(uint32_t series, int32_t daysAgo) override
		{
			GoTo(daysAgo);
			// GetCount (0x00476160) also counts the next point after the period, and the first one of the series when the
			// whole period is before it. So 1 can mean "nothing that old", 2 cannot.
			float points = 0.0f;
			return warehouse_.GetCount(series, *longAgo_, *day_, points) && points >= 2.0f;
		}

	private:
		void GoTo(int32_t daysAgo)
		{
			day_->Copy(today_);
			*day_ -= daysAgo;
		}

		cISC4HistoryWarehouse& warehouse_;
		cIGZDate& today_;
		cRZAutoRefCount<cIGZDate> day_;
		cRZAutoRefCount<cIGZDate> longAgo_;
	};

	// gzcom-dll declares GetGlobalLE as float, but the game's (0x006FC9E0, slot 34 of vtable 0x00AB2C10) returns a byte:
	// it ends with "mov al, bl", and the game's own caller at 0x004154F0 reads al. Called as declared, it would leave the
	// result of an empty floating point stack.
	float LifeExpectancy(cISC4ResidentialSimulator& residential)
	{
		using GetGlobalLE = uint8_t(__thiscall*)(cISC4ResidentialSimulator*);
		constexpr std::size_t kSlot = 34;
		void** const vtable = *reinterpret_cast<void***>(&residential);
		return static_cast<float>(reinterpret_cast<GetGlobalLE>(vtable[kSlot])(&residential));
	}
}

bool Population::ReadCity(cISC4City& city, Data& data)
{
	cISC4Simulator* const simulator = city.GetSimulator();
	cIGZDate* const today = simulator ? simulator->GetSimDate() : nullptr;
	cISC4ResidentialSimulator* const residential = city.GetResidentialSimulator();
	cISC4HistoryWarehouse* const warehouse = city.GetHistoryWarehouse();
	if (!today || !residential || !warehouse) return false;
	GameHistory history(*warehouse, *today);
	if (!history.IsReady()) return false;

	data = {};
	data.population = residential->GetPopulation();
	data.educationQuotient = residential->GetGlobalEQ();
	data.healthQuotient = residential->GetGlobalHQ();
	data.lifeExpectancy = LifeExpectancy(*residential);
	data.populationMonthAgo = Rounded(PastValue(history, kSeriesPopulation, kMonth));
	// Today is the last recorded value of a series.
	data.commercialJobs = Rounded(history.At(kSeriesCommercialJobs, 0));
	data.industrialJobs = Rounded(history.At(kSeriesIndustrialJobs, 0));
	for (std::size_t n = 0; n < kWealthLevels; ++n) data.residents[n] = Rounded(history.At(kSeriesResidents[n], 0));
	for (std::size_t n = 0; n < kAgeGroups; ++n) data.ages[n] = history.At(kSeriesFirstAge + static_cast<uint32_t>(n), 0);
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
