// Makes the same lists as the original menus. Sources: SimCity 4.exe 1.1.641 (disasm) and, for the submenus, the README of
// https://github.com/memo33/submenus-dll.
//  * Buildings, 0x007EFF40: every building type that is not residential, commercial or industrial (flags of the building
//    profile) and has a lot that exists (0xEA260589). Its menus: MenusOf. Cost 0x49CAC341, order 0x8A2602B9. Conditional
//    buildings (0xEA3209F8) depend on the civic building simulator, and those with 0xEA2E078B can be built once. The rules
//    are in AvailabilityOf.
//  * Networks and plants, 0x0078EF30: exemplars of the groups 0x2A3858E4 and 0xE83E0437. A property marks the menu:
//    0x4000 to 0x4005 for networks (0x007F3ABE, 0x007F3B20, 0x007F3CB9 to 0x007F3D4B), 0x8A2602BB for plants (0x007EDB32).
//    That property, or else the instance, is the ID for the tool (0x0078EDD9, 0x0078EE79).
//  * Terrain and disasters, 0x007EC620 and 0x007F4CF2: exemplars of the groups 0x6A01FC2A and 0x29B6C670 in which
//    0x8A2602BA is missing or 0 (0x0078F014 to 0x0078F02A). A property marks the menu of a terrain tool;
//    a disaster must have 0x8A416A99 (0x0078F030).
//  * Submenus: exemplars of the first group with the class 1 (0x8A2602CC). Networks with the class 2 and plants are in the
//    submenu 0x8A2602CA.
//  * Values in the texts, such as #m:ea54d286#: 0x0078EAC0. Money or a number, decimals with two digits, and the first value of a
//    property with several (0x0078D810).
// Confidence: probable. The submenus, networks and plants are not yet tested in game.

#include "catalogue/CatalogueReader.h"
#include "catalogue/Exemplar.h"
#include "core/Locale.h"
#include "core/Log.h"
#include "statistics/StatisticsModel.h"

#include "cIGZPersistResourceKeyFilter.h"
#include "cIGZPersistResourceKeyList.h"
#include "cIGZPersistResourceManager.h"
#include "cISC4BuildingDevelopmentSimulator.h"
#include "cISC4BuildingOccupant.h"
#include "cISC4City.h"
#include "cISC4CivicBuildingSimulator.h"
#include "cISC4LotConfigurationManager.h"
#include "cISC4OrdinanceSimulator.h"
#include "cISC4TrafficSimulator.h"
#include "cRZAutoRefCount.h"
#include "cRZUnknown.h"
#include "GZServPtrs.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace
{
	using namespace Catalogue;

	constexpr uint32_t kExemplarType = 0x6534284A, kMenuItemGroup = 0x2A3858E4, kPlantGroup = 0xE83E0437;
	constexpr uint32_t kTerrainGroup = 0x6A01FC2A, kDisasterGroup = 0x29B6C670;
	constexpr uint32_t kNotInMenus = 0x8A2602BA;

	constexpr uint32_t kOccupantGroups = 0xAA1DD396, kLotResourceKey = 0xEA260589;
	constexpr uint32_t kUserVisibleName = 0x8A416A99, kItemName = 0x899AFBAD;
	constexpr uint32_t kItemDescriptionKey = 0xCA416AB5, kItemDescription = 0x8A2602A9;
	constexpr uint32_t kItemIcon = 0x8A2602B8, kItemOrder = 0x8A2602B9, kItemButton = 0x8A2602BB, kPlopCost = 0x49CAC341;
	constexpr uint32_t kIsConditional = 0xEA3209F8, kOnlyOnce = 0xEA2E078B;
	// Properties of the Submenus DLL, and the values of the class.
	constexpr uint32_t kBuildingSubmenus = 0xAA1DD399, kSubmenuParent = 0x8A2602CA, kItemClass = 0x8A2602CC;
	constexpr uint32_t kClassSubmenu = 1, kClassNetwork = 2, kClassShownInSubmenus = 8;
	// For Traits.
	constexpr uint32_t kDepartments = 0xEA54D283, kPowerPlantType = 0x27812853, kPatients = 0x69220415, kQuery = 0x2A499F85;
	constexpr uint32_t kOccupantSize = 0x27812810, kCapacitySatisfied = 0x27812834;
	// The menu of the power plants leaves this group out while the ordinance is on (0x007F3AF1 to 0x007F3B1B).
	constexpr uint32_t kNuclearGroup = 0x6A650FFE;
	constexpr uint32_t kNuclearFreeZone = 0xE0D0722E;
	// The kind of a ferry terminal. The menu refuses a terminal when the city has 16 of its kind (0x007F04BE to 0x007F04FA); the
	// placement tool only counts down from there, so it would let one more through.
	constexpr uint32_t kFerryKind = 0x0BD86FD3;
	constexpr uint32_t kDefaultIcon = 0x144161EC;
	constexpr uint32_t kDefaultMenuItemOrder = 1000;    // 0x0078F083

	struct NetworkMenu { uint32_t marker, menu; };
	constexpr NetworkMenu kNetworkMenus[] = { { 0x4000, MenuId::kRoad }, { 0x4001, MenuId::kRail }, { 0x4002, MenuId::kMiscTransit },
		{ 0x4003, MenuId::kPower }, { 0x4004, MenuId::kWater }, { 0x4005, MenuId::kHighway } };

	class MenuItemFilter final : public cRZUnknown, public cIGZPersistResourceKeyFilter
	{
	public:
		bool QueryInterface(uint32_t riid, void** ppvObj) override
		{
			if (riid != GZIID_cIGZPersistResourceKeyFilter) return cRZUnknown::QueryInterface(riid, ppvObj);
			*ppvObj = static_cast<cIGZPersistResourceKeyFilter*>(this);
			AddRef();
			return true;
		}
		uint32_t AddRef() override { return cRZUnknown::AddRef(); }
		uint32_t Release() override { return cRZUnknown::Release(); }

		bool IsKeyIncluded(cGZPersistResourceKey const& key) override
		{
			return key.type == kExemplarType && (key.group == kMenuItemGroup || key.group == kPlantGroup || key.group == kTerrainGroup || key.group == kDisasterGroup);
		}
	};

	std::vector<cGZPersistResourceKey> ListMenuItems()
	{
		const cIGZPersistResourceManagerPtr resources;
		cRZAutoRefCount<cIGZPersistResourceKeyList> list;
		cRZAutoRefCount<MenuItemFilter> filter(new MenuItemFilter(), cRZAutoRefCount<MenuItemFilter>::kAddRef);
		if (!resources || !resources->GetAvailableResourceList(list.AsPPObj(), filter) || !list) return {};
		std::vector<cGZPersistResourceKey> keys;
		keys.reserve(list->Size());
		for (uint32_t n = 0; n < list->Size(); ++n) keys.push_back(list->GetKey(n));
		return keys;
	}

	std::vector<uint32_t> ListBuildings(cISC4City& city)
	{
		cISC4BuildingDevelopmentSimulator* const simulator = city.GetBuildingDevelopmentSimulator();
		if (!simulator) return {};
		// As the game does (0x00697B80): without an array it only returns the count.
		uint32_t count = 0;
		count = static_cast<uint32_t>(simulator->GetAllBuildingTypes(nullptr, count));
		std::vector<uint32_t> types(count);
		if (count > 0) simulator->GetAllBuildingTypes(types.data(), count);
		return types;
	}

	bool IsGrowable(const cISC4BuildingDevelopmentSimulator& simulator, uint32_t type)
	{
		using Profile = cISC4BuildingOccupant::BuildingProfile;
		constexpr uint32_t growable = Profile::BuildingCategoryFlagResidential | Profile::BuildingCategoryFlagCommercial |
			Profile::BuildingCategoryFlagIndustrial;
		return (simulator.GetBuildingProfile(type).buildingCategoryFlags & growable) != 0;
	}

	Traits ReadTraits(const Exemplar& exemplar)
	{
		Traits traits;
		traits.groups = exemplar.Numbers(kOccupantGroups);
		traits.submenus = exemplar.Numbers(kBuildingSubmenus);
		traits.departments = exemplar.Numbers(kDepartments);
		traits.powerPlantTypes = exemplar.Numbers(kPowerPlantType);
		traits.patients = exemplar.Number(kPatients);
		traits.queries = exemplar.Numbers(kQuery);
		const std::vector<float> size = exemplar.Decimals(kOccupantSize);
		if (size.size() == 3) traits.height = size[1];
		traits.hasJobs = exemplar.Has(kCapacitySatisfied);
		traits.isConditional = exemplar.Flag(kIsConditional);
		return traits;
	}

	// A text of an item with its values, such as the monthly cost of a building.
	std::string TextOf(const Exemplar& exemplar, uint32_t keyProperty, uint32_t textProperty)
	{
		const Population::NumberStyle style = Locale::WindowsNumberStyle();
		return FillValues(exemplar.Text(keyProperty, textProperty), [&](uint32_t property, bool isMoney) -> std::optional<std::string> {
			const auto amount = exemplar.AmountOf(property);
			if (!amount) return {};
			constexpr float kHundredths = 0.01f;   // the game writes decimals with two digits
			const double size = isMoney ? std::abs(amount->value) : amount->value;
			const std::string number = amount->hasDecimals ? Statistics::Format(static_cast<float>(size), kHundredths, style) : Population::FormatNumber(static_cast<int64_t>(size), style);
			return isMoney ? (amount->value < 0.0 ? "-\xC2\xA7" : "\xC2\xA7") + number : number; });
	}

	// What every item of a menu has. False when it has no name.
	bool ReadItem(const Exemplar& exemplar, Item& item)
	{
		item.name = TextOf(exemplar, kUserVisibleName, kItemName);
		item.description = TextOf(exemplar, kItemDescriptionKey, kItemDescription);
		item.icon = exemplar.Number(kItemIcon, kDefaultIcon);
		Prepare(item);
		return !item.name.empty();
	}
}

void Catalogue::CatalogueReader::Start(cISC4City& city)
{
	Stop();
	menuItems_ = ListMenuItems();
	buildings_ = ListBuildings(city);
}

void Catalogue::CatalogueReader::Stop()
{
	menuItems_.clear();
	buildings_.clear();
	seen_.clear();
	content_ = {};
	conditions_.clear();
	nextMenuItem_ = nextBuilding_ = 0;
	complete_ = false;
}

bool Catalogue::CatalogueReader::Advance(cISC4City& city, uint32_t milliseconds)
{
	if (complete_) return false;
	using Clock = std::chrono::steady_clock;   // GetTickCount only moves every 16 ms
	const Clock::time_point end = Clock::now() + std::chrono::milliseconds(milliseconds);
	const std::size_t before = content_.items.size();
	// The buildings come last: their menus depend on the submenus.
	while (nextMenuItem_ < menuItems_.size() && Clock::now() < end)
	{
		ReadMenuItem(menuItems_[nextMenuItem_++]);
		if (nextMenuItem_ == menuItems_.size())
			for (Item& item : content_.items) KeepMenusThatExist(item.menus, content_.submenus);
	}
	if (nextMenuItem_ == menuItems_.size())
	{
		while (nextBuilding_ < buildings_.size() && Clock::now() < end) ReadBuilding(city, buildings_[nextBuilding_++]);
		complete_ = nextBuilding_ == buildings_.size();
	}
	if (complete_)
		Log::Write(Log::Level::Info, "Menus: %u items, %u submenus.", static_cast<unsigned>(content_.items.size()),
			static_cast<unsigned>(content_.submenus.Size()));
	return complete_ || content_.items.size() != before;
}

void Catalogue::CatalogueReader::ReadMenuItem(const cGZPersistResourceKey& key)
{
	if (!seen_.emplace(key.group, key.instance).second) return;
	const Exemplar exemplar(key);
	if (!exemplar.IsValid()) return;
	if (key.group == kMenuItemGroup && exemplar.Number(kItemClass) == kClassSubmenu) ReadSubmenu(exemplar, key);
	else if (key.group == kTerrainGroup || key.group == kDisasterGroup) ReadGodTool(exemplar, key);
	else ReadNetworkOrPlant(exemplar, key);
}

void Catalogue::CatalogueReader::ReadSubmenu(const Exemplar& exemplar, const cGZPersistResourceKey& key)
{
	Submenu submenu;
	submenu.id = exemplar.Number(kItemButton, key.instance);
	submenu.parent = exemplar.Number(kSubmenuParent);
	submenu.icon = exemplar.Number(kItemIcon, kDefaultIcon);
	submenu.order = static_cast<int32_t>(exemplar.Number(kItemOrder, kDefaultMenuItemOrder));
	submenu.name = exemplar.Text(kUserVisibleName, kItemName);
	submenu.description = TextOf(exemplar, kItemDescriptionKey, kItemDescription);
	content_.submenus.Add(std::move(submenu));
}

void Catalogue::CatalogueReader::ReadNetworkOrPlant(const Exemplar& exemplar, const cGZPersistResourceKey& key)
{
	Item item;
	const bool isPlant = key.group == kPlantGroup;
	item.use = isPlant ? Use::Plant : Use::Network;
	item.type = key.instance;
	item.id = exemplar.Number(kItemButton, key.instance);
	item.order = static_cast<int32_t>(exemplar.Number(kItemOrder, kDefaultMenuItemOrder));
	// The submenu goes first, see KeepMenusThatExist.
	const uint32_t submenu = exemplar.Number(kSubmenuParent);
	if (submenu != 0 && (isPlant || exemplar.Number(kItemClass) == kClassNetwork)) item.menus.push_back(submenu);
	if (isPlant && exemplar.Has(kItemButton)) item.menus.push_back(MenuId::kFlora);
	if (!isPlant)
		for (const NetworkMenu& menu : kNetworkMenus) if (exemplar.Has(menu.marker)) item.menus.push_back(menu.menu);
	if (!item.menus.empty() && ReadItem(exemplar, item)) content_.items.push_back(std::move(item));
}

void Catalogue::CatalogueReader::ReadGodTool(const Exemplar& exemplar, const cGZPersistResourceKey& key)
{
	const bool isDisaster = key.group == kDisasterGroup;
	if (exemplar.Number(kNotInMenus) != 0) return;
	Item item;
	item.use = isDisaster ? Use::Disaster : Use::Terrain;
	item.type = key.instance;
	item.id = exemplar.Number(kItemButton, key.instance);
	item.order = static_cast<int32_t>(exemplar.Number(kItemOrder, kDefaultMenuItemOrder));
	if (isDisaster)
	{
		if (exemplar.Has(kUserVisibleName)) item.menus.push_back(MenuId::kDisasters);
	}
	else
		for (const uint32_t menu : { MenuId::kMountains, MenuId::kValleys, MenuId::kLevel, MenuId::kAnimals })
			if (exemplar.Has(menu)) item.menus.push_back(menu);
	if (!item.menus.empty() && ReadItem(exemplar, item)) content_.items.push_back(std::move(item));
}

void Catalogue::CatalogueReader::ReadBuilding(cISC4City& city, uint32_t type)
{
	cISC4BuildingDevelopmentSimulator& simulator = *city.GetBuildingDevelopmentSimulator();
	cISC4LotConfigurationManager* const lots = city.GetLotConfigurationManager();
	cGZPersistResourceKey key;
	if (!lots || IsGrowable(simulator, type) || !simulator.GetBuildingKeyFromType(type, key)) return;
	const Exemplar exemplar(key);
	if (!exemplar.IsValid()) return;

	const Traits traits = ReadTraits(exemplar);
	Item building;
	building.type = key.instance;
	building.id = exemplar.Number(kLotResourceKey);
	building.menus = MenusOf(traits, content_.submenus);
	if (building.menus.empty() || !building.id || !lots->GetLotConfiguration(building.id) || !ReadItem(exemplar, building)) return;
	building.cost = exemplar.Number(kPlopCost);
	// The game puts buildings and networks in one order this way (0x007F05A6).
	building.order = static_cast<int32_t>((exemplar.Number(kItemOrder) << 16) + building.cost);
	building.shownInSubmenus = exemplar.Number(kItemClass) == kClassShownInSubmenus;

	const uint32_t onlyOnce = exemplar.Number(kOnlyOnce);
	const bool isNuclear = std::find(traits.groups.begin(), traits.groups.end(), kNuclearGroup) != traits.groups.end();
	const std::optional<uint32_t> ferry = exemplar.Has(kFerryKind) ? std::optional<uint32_t>(exemplar.Number(kFerryKind)) : std::nullopt;
	content_.items.push_back(std::move(building));
	if (!traits.isConditional && onlyOnce == 0 && !isNuclear && !ferry) return;
	conditions_.push_back({ content_.items.size() - 1, onlyOnce, traits.isConditional, isNuclear, ferry });
	Update(city, conditions_.back(), false);
}

bool Catalogue::CatalogueReader::UpdateAvailability(cISC4City& city, bool everythingUnlocked)
{
	bool changed = false;
	for (const Condition& condition : conditions_) changed = Update(city, condition, everythingUnlocked) || changed;
	return changed;
}

bool Catalogue::CatalogueReader::Update(cISC4City& city, const Condition& condition, bool everythingUnlocked)
{
	const Conditions now = ConditionsNow(city, condition, everythingUnlocked);
	Item& item = content_.items[condition.item];
	const bool changed = item.availability != AvailabilityOf(now) || item.isSecret != IsSecret(now);
	item.availability = AvailabilityOf(now);
	item.isSecret = IsSecret(now);
	return changed;
}

bool Catalogue::CatalogueReader::IsAvailable(Use use, uint32_t id) const
{
	return std::any_of(content_.items.begin(), content_.items.end(), [&](const Item& item)
		{ return item.use == use && item.id == id && item.availability == Availability::Available; });
}

Catalogue::Conditions Catalogue::CatalogueReader::ConditionsNow(cISC4City& city, const Condition& condition, bool everythingUnlocked) const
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
		buildings->GetConditionalBuildingStatus(content_.items[condition.item].type) : nullptr;
	conditions.earned = status && (status->status & Simulator::ConditionalBuildingStatusAvailable);
	conditions.secret = status && (status->status & Simulator::ConditionalBuildingStatusHidden);
	cISC4TrafficSimulator* const traffic = city.GetTrafficSimulator();
	if (condition.ferry && traffic) conditions.ferries = static_cast<uint32_t>(traffic->GetFerryTerminalCount(*condition.ferry));
	return conditions;
}
