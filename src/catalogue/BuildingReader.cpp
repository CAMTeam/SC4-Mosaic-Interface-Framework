// Makes the same list as the original menus. Source: the function that fills them, 0x007EFF40 of SimCity 4.exe 1.1.641
// (disasm), which goes over every building type and keeps those
//  * that are not residential, commercial or industrial (flags of the building profile),
//  * with an occupant group of the menu (property 0xAA1DD396),
//  * with a lot that exists (0xEA260589).
// It takes the name from 0x8A416A99, 0x899AFBAD or 0x20, the description from 0xCA416AB5, 0x8A2602A9 or 0x20, and the icon
// (0x8A2602B8), cost (0x49CAC341) and order (0x8A2602B9). Conditional buildings (0xEA3209F8) depend on the civic building
// simulator, and those with 0xEA2E078B can be built once. The rules are in AvailabilityOf.
// The slots were compared with the executable. Confidence: probable. Not yet tested in game.

#include "catalogue/BuildingReader.h"
#include "core/Log.h"

#include "cGZPersistResourceKey.h"
#include "cIGZPersistResourceManager.h"
#include "cIGZVariant.h"
#include "cISC4BuildingDevelopmentSimulator.h"
#include "cISC4BuildingOccupant.h"
#include "cISC4City.h"
#include "cISC4CivicBuildingSimulator.h"
#include "cISC4LotConfigurationManager.h"
#include "cISC4OrdinanceSimulator.h"
#include "cISCProperty.h"
#include "cISCPropertyHolder.h"
#include "cISCResExemplar.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "GZServPtrs.h"
#include "SCPropertyUtil.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

#include <algorithm>
#include <chrono>

namespace
{
	using namespace Catalogue;

	constexpr uint32_t kOccupantGroups = 0xAA1DD396;
	constexpr uint32_t kLotResourceKey = 0xEA260589;
	constexpr uint32_t kUserVisibleName = 0x8A416A99, kItemName = 0x899AFBAD, kExemplarName = 0x00000020;
	constexpr uint32_t kItemDescriptionKey = 0xCA416AB5, kItemDescription = 0x8A2602A9;
	constexpr uint32_t kItemIcon = 0x8A2602B8, kItemOrder = 0x8A2602B9, kPlopCost = 0x49CAC341;
	constexpr uint32_t kIsConditional = 0xEA3209F8, kOnlyOnce = 0xEA2E078B;
	// The game allows 16 of a group of these, its ferry terminals. Its own menus count them: they stay there.
	constexpr uint32_t kLimitedGroup = 0x0BD86FD3;
	// The menu of the power plants leaves this group out while the ordinance is on (0x007F3AF1 to 0x007F3B1B).
	constexpr uint32_t kNuclearGroup = 0x6A650FFE;
	constexpr uint32_t kNuclearFreeZone = 0xE0D0722E;
	constexpr uint32_t kDefaultIcon = 0x144161EC;

	std::vector<uint32_t> ReadGroups(const cISCPropertyHolder& properties)
	{
		const cISCProperty* const property = properties.GetProperty(kOccupantGroups);
		const cIGZVariant* const value = property ? property->GetPropertyValue() : nullptr;
		if (!value || value->GetType() != cIGZVariant::Uint32Array) return {};
		const uint32_t* const groups = value->RefUint32();
		return groups ? std::vector<uint32_t>(groups, groups + value->GetCount()) : std::vector<uint32_t>();
	}

	std::string ReadText(const cISCPropertyHolder& properties, uint32_t keyProperty, uint32_t textProperty)
	{
		StringResourceKey key;
		cRZAutoRefCount<cIGZString> localized;
		if (SCPropertyUtil::GetPropertyValue(&properties, keyProperty, key) &&
			StringResourceManager::GetLocalizedString(key, localized) && localized && localized->Strlen() > 0)
			return ToUtf8({ localized->ToChar(), localized->Strlen() });
		for (const uint32_t property : { textProperty, kExemplarName })
		{
			cRZBaseString text;
			if (SCPropertyUtil::GetPropertyValue(&properties, property, static_cast<cIGZString&>(text)) && text.Strlen() > 0)
				return ToUtf8({ text.ToChar(), text.Strlen() });
		}
		return {};
	}

	uint32_t ReadNumber(const cISCPropertyHolder& properties, uint32_t property, uint32_t fallback)
	{
		uint32_t value = fallback;
		return SCPropertyUtil::GetPropertyValue(&properties, property, value) ? value : fallback;
	}

	bool IsGrowable(const cISC4BuildingDevelopmentSimulator& simulator, uint32_t type)
	{
		using Profile = cISC4BuildingOccupant::BuildingProfile;
		constexpr uint32_t growable = Profile::BuildingCategoryFlagResidential | Profile::BuildingCategoryFlagCommercial |
			Profile::BuildingCategoryFlagIndustrial;
		return (simulator.GetBuildingProfile(type).buildingCategoryFlags & growable) != 0;
	}
}

void Catalogue::BuildingReader::Start(cISC4City& city)
{
	Stop();
	cISC4BuildingDevelopmentSimulator* const simulator = city.GetBuildingDevelopmentSimulator();
	if (!simulator) return;
	// As the game does (0x00697B80): without an array it only returns the count.
	uint32_t count = 0;
	count = static_cast<uint32_t>(simulator->GetAllBuildingTypes(nullptr, count));
	types_.resize(count);
	if (count > 0) simulator->GetAllBuildingTypes(types_.data(), count);
	complete_ = types_.empty();
}

void Catalogue::BuildingReader::Stop()
{
	types_.clear();
	buildings_.clear();
	conditions_.clear();
	next_ = 0;
	complete_ = false;
}

bool Catalogue::BuildingReader::Advance(cISC4City& city, uint32_t milliseconds)
{
	if (complete_ || types_.empty()) return false;
	const std::size_t before = buildings_.size();
	using Clock = std::chrono::steady_clock;   // GetTickCount only moves every 16 ms
	const Clock::time_point end = Clock::now() + std::chrono::milliseconds(milliseconds);
	while (next_ < types_.size() && Clock::now() < end) ReadBuilding(city, types_[next_++]);
	if (next_ == types_.size())
	{
		complete_ = true;
		Log::Write(Log::Level::Info, "Buildings: %u of %u types can be placed.", static_cast<unsigned>(buildings_.size()),
			static_cast<unsigned>(types_.size()));
	}
	return complete_ || buildings_.size() != before;
}

void Catalogue::BuildingReader::ReadBuilding(cISC4City& city, uint32_t type)
{
	cISC4BuildingDevelopmentSimulator& simulator = *city.GetBuildingDevelopmentSimulator();
	const cIGZPersistResourceManagerPtr resources;
	cGZPersistResourceKey key;
	cRZAutoRefCount<cISCResExemplar> exemplar;
	if (!resources || IsGrowable(simulator, type) || !simulator.GetBuildingKeyFromType(type, key) ||
		!resources->GetResource(key, GZIID_cISCResExemplar, exemplar.AsPPVoid(), 0, nullptr) || !exemplar) return;
	const cISCPropertyHolder* const properties = exemplar->AsISCPropertyHolder();
	if (!properties || properties->HasProperty(kLimitedGroup)) return;

	Building building;
	const std::vector<uint32_t> groups = ReadGroups(*properties);
	building.categories = CategoryBits(groups);
	building.lot = ReadNumber(*properties, kLotResourceKey, 0);
	cISC4LotConfigurationManager* const lots = city.GetLotConfigurationManager();
	if (!building.categories || !building.lot || !lots || !lots->GetLotConfiguration(building.lot)) return;
	building.type = key.instance;
	building.name = ReadText(*properties, kUserVisibleName, kItemName);
	building.description = ReadText(*properties, kItemDescriptionKey, kItemDescription);
	if (building.name.empty()) return;
	building.icon = ReadNumber(*properties, kItemIcon, kDefaultIcon);
	building.cost = ReadNumber(*properties, kPlopCost, 0);
	building.order = ReadNumber(*properties, kItemOrder, 0);
	Prepare(building);

	bool conditional = false;
	SCPropertyUtil::GetPropertyValue(properties, kIsConditional, conditional);
	const uint32_t onlyOnce = ReadNumber(*properties, kOnlyOnce, 0);
	const bool isNuclear = std::find(groups.begin(), groups.end(), kNuclearGroup) != groups.end();
	buildings_.push_back(std::move(building));
	if (!conditional && onlyOnce == 0 && !isNuclear) return;
	conditions_.push_back({ buildings_.size() - 1, onlyOnce, conditional, isNuclear });
	buildings_.back().availability = AvailabilityNow(city, conditions_.back(), false);
}

bool Catalogue::BuildingReader::UpdateAvailability(cISC4City& city, bool everythingUnlocked)
{
	bool changed = false;
	for (const Condition& condition : conditions_)
	{
		const Availability now = AvailabilityNow(city, condition, everythingUnlocked);
		Availability& before = buildings_[condition.building].availability;
		changed = changed || before != now;
		before = now;
	}
	return changed;
}

bool Catalogue::BuildingReader::IsAvailable(uint32_t lot) const
{
	return std::any_of(buildings_.begin(), buildings_.end(),
		[lot](const Building& building) { return building.lot == lot && building.availability == Availability::Available; });
}

Catalogue::Availability Catalogue::BuildingReader::AvailabilityNow(cISC4City& city, const Condition& condition, bool everythingUnlocked) const
{
	using Simulator = cISC4CivicBuildingSimulator;
	Simulator* const buildings = city.GetCivicBuildingSimulator();
	cISC4OrdinanceSimulator* const ordinances = city.GetOrdinanceSimulator();
	Conditions conditions;
	conditions.everythingUnlocked = everythingUnlocked;
	conditions.needsToBeEarned = condition.needsToBeEarned;
	conditions.forbidden = condition.isNuclear && ordinances && ordinances->IsOrdinanceOn(kNuclearFreeZone);
	conditions.alreadyBuilt = condition.onlyOnce != 0 && buildings && buildings->IsBuildingExcluded(condition.onlyOnce);
	const Simulator::ConditionalBuildingStatus* const status = condition.needsToBeEarned && buildings ?
		buildings->GetConditionalBuildingStatus(buildings_[condition.building].type) : nullptr;
	conditions.earned = status && (status->status & Simulator::ConditionalBuildingStatusAvailable);
	conditions.secret = status && (status->status & Simulator::ConditionalBuildingStatusHidden);
	return AvailabilityOf(conditions);
}
