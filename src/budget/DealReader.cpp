// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * Neighbours simulator, vtable 0x00AB1EE0; deals 0x00AB1DD8; city of the region 0x00A8FB20. The slots and arguments of
//    gzcom-dll were compared with them.
//  * The original window (0x0077E600, 0x0078BDD0) adds a proposal for every possible deal to the simulator and takes the ones
//    that the player did not accept out again when it closes. Until then the simulator must not run: it would accept them all
//    (0x006D0E50). Here a proposal only enters the simulator when the player begins the deal, so nothing must be undone.
//  * ProposeDeals (0x006D21A0) checks the connection, the amounts and the money of both cities.
//  * A deal begins with Activate (0x006CE640) and SetAmount (0x006CF960) and ends with Cancel (0x006CE610).
// Confidence: probable. Not yet tested in game.

#include "budget/DealReader.h"
#include "catalogue/CatalogueModel.h"

#include "cIGZString.h"
#include "cISC4City.h"
#include "cISC4NeighborDeal.h"
#include "cISC4NeighborsSimulator.h"
#include "cISC4RegionalCity.h"
#include "cISCPropertyHolder.h"
#include "cISCResExemplar.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "SC4List.h"
#include "SCPropertyUtil.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <optional>
#include <tuple>

namespace
{
	using namespace Budget;
	using DealList = SC4List<cRZAutoRefCount<cISC4NeighborDeal>>;

	// The state of a deal, from the functions above.
	enum DealFlag : int32_t
	{
		kProposed = 0x1,
		kActive = 0x2,
		kFailed = 0x38,      // no connection, no money or no room for the garbage: the game ends it soon
		kCopy = 0x80,        // not of the simulator
		kUnderWatch = 0x300  // after a failure; the game refuses another amount for some time
	};

	// The place in the region tells the cities apart: two can have the same name.
	uint32_t PlaceOf(const cISC4RegionalCity& city)
	{
		int32_t x = 0, z = 0;
		city.GetPosition(x, z);
		return static_cast<uint32_t>(x) << 16 | (static_cast<uint32_t>(z) & 0xFFFF);
	}

	int64_t SmallestAmount(cISC4NeighborsSimulator& simulator, uint32_t type)
	{
		// Properties of the exemplar 0x6534284A, 0x7A4A8458, 0x6A469021.
		const uint32_t property = type == kBuyPower || type == kSellPower ? 0xEA46932C : type == kBuyWater || type == kSellWater ? 0x6A469337 : 0x8A46933D;
		float amount = 0.0f;
		cISCResExemplar* const tuning = simulator.GetTuningExemplar();
		if (!tuning || !SCPropertyUtil::GetPropertyValue(tuning->AsISCPropertyHolder(), property, amount)) return 0;
		return std::max<int64_t>(std::llround(amount), 1);
	}

	int64_t HighestAmount(cISC4NeighborsSimulator& simulator, uint32_t type, const cISC4RegionalCity& neighbour)
	{
		const double amount = simulator.GetDealMaxAmount(static_cast<int32_t>(type), &neighbour);
		return amount > 0.0 ? static_cast<int64_t>(std::min<double>(amount, std::numeric_limits<int32_t>::max())) : 0;
	}

	int64_t WithSign(uint32_t type, int64_t money) { return IsSale(type) ? money : -money; }

	std::optional<Deal> Describe(cISC4NeighborsSimulator& simulator, const cISC4NeighborDeal& source)
	{
		const cISC4RegionalCity* const neighbour = source.GetCityOnOtherSideOfConnection();
		if (!neighbour) return {};
		Deal deal;
		deal.type = static_cast<uint32_t>(source.GetType());
		deal.city = PlaceOf(*neighbour);
		cRZBaseString name;
		neighbour->GetCityName(name);
		deal.neighbour = Catalogue::ToUtf8({ name.ToChar(), name.Strlen() });
		deal.isActive = source.CheckFlagsOr(kActive);
		deal.isFixed = source.CheckFlagsOr(deal.isActive ? kUnderWatch : kUnderWatch | kFailed);
		if (deal.isActive)
		{
			deal.amount = source.GetAmount();
			deal.income = WithSign(deal.type, source.GetCost());
		}
		const int64_t highest = HighestAmount(simulator, deal.type, *neighbour);
		deal.step = DealStep(highest, SmallestAmount(simulator, deal.type));
		for (int64_t amount = deal.step; deal.step > 0 && amount <= highest; amount += deal.step)
		{
			const double money = simulator.GetDealCost(source.GetType(), static_cast<double>(amount), neighbour);
			deal.incomes.push_back(WithSign(deal.type, std::max<int64_t>(static_cast<int64_t>(money), 1)));   // as UpdateCost, 0x006CF9C0
		}
		return deal;
	}

	bool IsSame(const Deal& deal, uint32_t type, uint32_t city) { return deal.type == type && deal.city == city; }

	cISC4NeighborDeal* Find(const DealList& deals, uint32_t type, uint32_t city)
	{
		for (const cRZAutoRefCount<cISC4NeighborDeal>& deal : deals)
		{
			if (!deal || deal->CheckFlagsOr(kCopy) || static_cast<uint32_t>(deal->GetType()) != type) continue;
			const cISC4RegionalCity* const neighbour = deal->GetCityOnOtherSideOfConnection();
			if (neighbour && PlaceOf(*neighbour) == city) return deal;
		}
		return nullptr;
	}

	// The deals that the simulator has. One that ended stays in it until the next day and can begin again.
	std::vector<Deal> ReadKnownDeals(cISC4NeighborsSimulator& simulator)
	{
		std::vector<Deal> known;
		DealList list;
		simulator.FindDealsAll(list);
		for (const cRZAutoRefCount<cISC4NeighborDeal>& source : list)
		{
			if (!source || source->CheckFlagsOr(kCopy)) continue;
			if (std::optional<Deal> deal = Describe(simulator, *source)) known.push_back(std::move(*deal));
		}
		return known;
	}

	std::vector<Deal> ReadProposals(cISC4NeighborsSimulator& simulator)
	{
		std::vector<Deal> proposals;
		DealList list;
		simulator.ProposeDeals(list, false);
		for (const cRZAutoRefCount<cISC4NeighborDeal>& source : list)
			if (std::optional<Deal> deal = source ? Describe(simulator, *source) : std::nullopt) proposals.push_back(std::move(*deal));
		return proposals;
	}
}

void Budget::ReadDeals(cISC4City& city, bool withProposals, std::vector<Deal>& deals)
{
	cISC4NeighborsSimulator* const simulator = city.GetNeighborsSimulator();
	if (!simulator) { deals.clear(); return; }
	std::vector<Deal> proposals;
	if (withProposals) proposals = ReadProposals(*simulator);
	else std::copy_if(deals.begin(), deals.end(), std::back_inserter(proposals), [](const Deal& deal) { return !deal.isActive; });

	deals = ReadKnownDeals(*simulator);
	const auto isKnown = [&](const Deal& proposal) {
		return std::any_of(deals.begin(), deals.end(), [&](const Deal& deal) { return IsSame(deal, proposal.type, proposal.city); }); };
	proposals.erase(std::remove_if(proposals.begin(), proposals.end(), isKnown), proposals.end());
	deals.insert(deals.end(), proposals.begin(), proposals.end());

	// As in the original window: not both ways with the same neighbour.
	const std::vector<Deal> all = deals;
	const auto isImpossible = [&](const Deal& deal) {
		return !deal.isActive && (deal.step == 0 || deal.isFixed || std::any_of(all.begin(), all.end(), [&](const Deal& other) {
			return other.isActive && IsSame(other, OppositeOf(deal.type), deal.city); })); };
	deals.erase(std::remove_if(deals.begin(), deals.end(), isImpossible), deals.end());
	std::sort(deals.begin(), deals.end(), [](const Deal& a, const Deal& b) {
		return std::tie(a.type, a.neighbour, a.city) < std::tie(b.type, b.neighbour, b.city); });
}

void Budget::ApplyDeal(cISC4City& city, const Change& change)
{
	cISC4NeighborsSimulator* const simulator = city.GetNeighborsSimulator();
	if (!simulator) return;
	DealList known;
	simulator->FindDealsAll(known);
	cISC4NeighborDeal* deal = Find(known, change.id, change.city);
	if (change.amount <= 0)
	{
		if (deal && deal->CheckFlagsOr(kActive)) deal->Cancel();
		simulator->MarkDealsDirty();
		return;
	}

	DealList proposals;   // keeps the new deal alive until the end
	const bool isNew = !deal;
	if (isNew)
	{
		simulator->ProposeDeals(proposals, false);
		deal = Find(proposals, change.id, change.city);
	}
	if (!deal || deal->CheckFlagsOr(kUnderWatch)) return;
	const int64_t highest = HighestAmount(*simulator, change.id, *deal->GetCityOnOtherSideOfConnection());
	const int64_t amount = std::min(change.amount, highest);
	if (amount < SmallestAmount(*simulator, change.id)) return;   // it became impossible since the window was drawn

	if (!deal->CheckFlagsOr(kActive))
	{
		const cISC4NeighborDeal* const opposite = Find(known, OppositeOf(change.id), change.city);
		if ((opposite && opposite->CheckFlagsOr(kActive)) || deal->CheckFlagsOr(kFailed)) return;
		if (isNew) simulator->AddDeal(deal);
		deal->SetFlags(kProposed, true);   // one that ended does not have it any more, and Activate needs it
		if (!deal->Activate()) return;
	}
	deal->SetAmount(static_cast<int32_t>(amount));
	simulator->MarkDealsDirty();
}
