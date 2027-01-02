// Reads the same values as the original dashboard.
// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * Funds: cISC4BudgetSimulator::GetTotalFunds, read by the dashboard at 0x007EA9A3.
//  * Mayor rating: cISC4AuraSimulator::GetMayorRating, read at 0x007E8597.
//  * Demand: the RCI meter (0x007A93E0) adds the active demand of the types below, with the demand index 0x20000, and
//    uses the largest and smallest active demand as the ends of its scale. The types are set at 0x007ED36E to 0x007ED401.
//  * Speed: cISC4Simulator::IsPaused and GetSimSpeed, read by the speed buttons at 0x007E59D1.
// Confidence: probable. The monthly balance is the budget simulator's income minus its expense; compare it with the budget
// window in the game. Not yet tested in game.

#include "city/StatusReader.h"
#include "catalogue/CatalogueModel.h"
#include "core/Locale.h"

#include "cIGZDate.h"
#include "cISC4AuraSimulator.h"
#include "cISC4BudgetSimulator.h"
#include "cISC4City.h"
#include "cISC4Demand.h"
#include "cISC4DemandSimulator.h"
#include "cISC4ResidentialSimulator.h"
#include "cISC4Simulator.h"
#include "cRZBaseString.h"

#include <iterator>

namespace
{
	using namespace City;

	constexpr uint32_t kDemandIndex = 0x20000;
	constexpr uint32_t kResidential[] = { 0x1010, 0x1020, 0x1030 };
	constexpr uint32_t kCommercial[] = { 0x3110, 0x3120, 0x3320, 0x3130, 0x3330 };
	constexpr uint32_t kIndustrial[] = { 0x4200, 0x4300, 0x4400 };

	template <std::size_t Count>
	Demand ReadDemand(cISC4DemandSimulator& simulator, const uint32_t (&types)[Count])
	{
		Demand sum;
		for (const uint32_t type : types)
		{
			const cISC4Demand* const demand = simulator.GetDemand(type, kDemandIndex);
			if (!demand) continue;
			sum.value += demand->QueryActiveDemandValue();
			sum.largest += demand->QueryActiveDemandMax();
			sum.smallest += demand->QueryActiveDemandMin();
		}
		return sum;
	}

	Speed ReadSpeed(cISC4Simulator& simulator)
	{
		if (simulator.IsPaused()) return Speed::Paused;
		switch (simulator.GetSimSpeed())
		{
		case 0: return Speed::Slow;
		case 1: return Speed::Medium;
		default: return Speed::Fast;
		}
	}

	constexpr uint32_t kTextInstances[] = {
#define CITY_TEXT(name, instance, english) instance,
#include "city/CityTexts.def"
#undef CITY_TEXT
	};
	static_assert(std::size(kTextInstances) == static_cast<std::size_t>(Text::Count));
}

bool City::ReadStatus(cISC4City& city, StatusData& data)
{
	cISC4Simulator* const simulator = city.GetSimulator();
	cIGZDate* const today = simulator ? simulator->GetSimDate() : nullptr;
	cISC4BudgetSimulator* const budget = city.GetBudgetSimulator();
	cISC4AuraSimulator* const aura = city.GetAuraSimulator();
	cISC4DemandSimulator* const demand = city.GetDemandSimulator();
	cISC4ResidentialSimulator* const residential = city.GetResidentialSimulator();
	if (!today || !budget || !aura || !demand || !residential) return false;

	cRZBaseString name;
	city.GetCityName(name);
	data.cityName = Catalogue::ToUtf8({ name.ToChar(), name.Strlen() });
	data.date = Locale::FormatDate(today->Year(), today->Month(), today->DayOfMonth());
	data.founded = city.GetEstablished();
	data.speed = ReadSpeed(*simulator);
	data.funds = budget->GetTotalFunds();
	data.monthlyBalance = static_cast<int64_t>(budget->GetTotalMonthlyIncome()) - budget->GetTotalMonthlyExpense();
	data.population = residential->GetPopulation();
	data.mayorRating = aura->GetMayorRating();
	data.demands = { ReadDemand(*demand, kResidential), ReadDemand(*demand, kCommercial), ReadDemand(*demand, kIndustrial) };
	return true;
}

Texts City::LoadTexts()
{
	Texts texts = EnglishTexts();
	for (std::size_t n = 0; n < texts.size(); ++n) Locale::LoadText(kTextInstances[n], texts[n]);
	return texts;
}
