#include "catalogue/Submenus.h"

#include <algorithm>
#include <array>
#include <initializer_list>

namespace
{
	using namespace Catalogue;
	using Groups = std::span<const uint32_t>;

	// Occupant groups.
	constexpr uint32_t kPark = 0x1006, kRail = 0x1300, kBus = 0x1301, kSubway = 0x1302, kElevatedRail = 0x1303, kPassengerRail = 0x1305;
	constexpr uint32_t kFreightRail = 0x1306, kMonorail = 0x1307, kCarFerry = 0x1308, kPassengerFerry = 0x1309, kMiscTransit = 0x130A;
	constexpr uint32_t kPower = 0x1400, kWater = 0x1401, kWaste = 0x1402, kPolice = 0x1500, kJail = 0x1501, kFire = 0x1502;
	constexpr uint32_t kSchool = 0x1503, kCollege = 0x1504, kLibrary = 0x1505, kMuseum = 0x1506, kHealth = 0x1507, kAirport = 0x1508;
	constexpr uint32_t kSeaport = 0x1509, kLandmark = 0x150A, kReward = 0x150B, kPoliceLarge = 0x150D, kPoliceSmall = 0x150E;
	constexpr uint32_t kElementary = 0x150F, kHighSchool = 0x1510, kCourthouse = 0x1511, kClinic = 0x1512, kHospital = 0x1513;
	constexpr uint32_t kPrivateSchool = 0x1514, kPoliceDeluxe = 0x1515, kPoliceKiosk = 0x1516, kWaterTransit = 0x1519;
	constexpr uint32_t kHealthLarge = 0x151A, kHealthOther = 0x151C, kCemetery = 0x1700, kZoo = 0x1702, kAmbulances = 0x1904;
	constexpr uint32_t kBureaucracy = 0x1905, kStadium = 0x1906, kWorship = 0x1907, kNightClub = 0x1908, kOpera = 0x1909;
	constexpr uint32_t kTelevision = 0x1910, kStockExchange = 0x1913, kConvention = 0x1921, kStateFair = 0x1925, kMayorHouse = 0x1938;
	constexpr uint32_t kCasino = 0x1940;
	// Groups of two plugin families, BTE and SG.
	constexpr uint32_t kBteGroundRail = 0xB5C00DF9, kBteHybridRail = 0xB5C00DFA, kBteWaterfront = 0xB5C00DD6, kBteCanal = 0xB5C00DD8;
	constexpr uint32_t kSgCanal = 0xB5C00185, kBteReligious = 0xB5C00DDF, kBteEntertainment = 0xB5C00A0A, kSgEntertainment = 0xB5C00157;

	constexpr uint32_t kHealthDepartment = 0xAA538CB3, kGovernmentDepartment = 0xEA59717A, kRadioStationQuery = 0x0A8B9C43;
	constexpr uint32_t kManyPatients = 20000;
	constexpr float kLowStation = 15.5f;   // metres: lower is a station on the ground

	bool HasAny(const std::vector<uint32_t>& groups, Groups wanted)
	{
		return std::any_of(wanted.begin(), wanted.end(),
			[&](uint32_t group) { return std::find(groups.begin(), groups.end(), group) != groups.end(); });
	}

	template <typename... Each>
	bool Any(const Traits& traits, Each... groups)
	{
		const std::array<uint32_t, sizeof...(groups)> wanted{ groups... };
		return HasAny(traits.groups, wanted);
	}

	bool HasDepartment(const Traits& traits, uint32_t department)
	{
		return HasAny(traits.departments, std::span(&department, 1));
	}

	// The submenus that fill themselves, marked with * in the README of the Submenus DLL. Each has one rule.
	struct Rule
	{
		uint32_t submenu;
		bool (*fits)(const Traits&);
	};

	// A landmark with jobs or homes belongs to the zone of its kind.
	template <uint32_t Group>
	bool IsLandmarkOf(const Traits& traits) { return Any(traits, kLandmark) && Any(traits, Group) && traits.hasJobs; }

	bool IsPort(const Traits& traits) { return Any(traits, kAirport, kSeaport); }
	bool IsHybridRail(const Traits& traits) { return Any(traits, kBteHybridRail) || (Any(traits, kMonorail) && Any(traits, kPassengerRail)); }
	bool IsRailOnly(const Traits& traits) { return Any(traits, kRail) && !Any(traits, kElevatedRail) && !IsPort(traits); }
	bool IsMultiModal(const Traits& traits)
	{
		return Any(traits, kRail, kMiscTransit) && Any(traits, kElevatedRail) && Any(traits, kPassengerRail, kMonorail) && !IsPort(traits);
	}
	// Bus, subway and elevated rail, without the larger stations that have trains too.
	bool IsLocalTransit(const Traits& traits) { return Any(traits, kMiscTransit) && !Any(traits, kPassengerRail, kMonorail) && !IsPort(traits); }
	bool IsGroundRail(const Traits& traits)
	{
		return Any(traits, kBteGroundRail) || (Any(traits, kElevatedRail) && traits.height > 0.0f && traits.height <= kLowStation);
	}
	bool IsCanal(const Traits& traits) { return Any(traits, kBteCanal, kSgCanal); }
	bool IsSmallHospital(const Traits& traits) { return Any(traits, kClinic) || !Any(traits, kHealthLarge, kAmbulances); }
	bool IsOrdinaryHospital(const Traits& traits) { return Any(traits, kHealth) && Any(traits, kHospital) && !Any(traits, kHealthOther); }

	enum PowerPlant : uint32_t { Coal = 1, Hydrogen = 2, NaturalGas = 3, Nuclear = 5, Oil = 6, Solar = 7, Waste = 8, Wind = 9, Auxiliary = 10 };

	bool IsPlant(const Traits& traits, std::initializer_list<uint32_t> types) { return HasAny(traits.powerPlantTypes, std::span(types.begin(), types.size())); }

	constexpr uint32_t kGovernment = 0x9FAF7A3B, kReligion = 0x26EB3057, kEntertainment = 0xBE9FDA0C, kCanals = 0x03C6629C;

	constexpr Rule kRules[] = {
		{ 0x93DADFE9, &IsLandmarkOf<0x11010> },   // homes, by wealth
		{ 0x984E5034, &IsLandmarkOf<0x11020> },
		{ 0x9F83F133, &IsLandmarkOf<0x11030> },
		{ 0x11BF1CA9, &IsLandmarkOf<0x13110> },   // shops
		{ 0x24C43253, &IsLandmarkOf<0x13120> },
		{ 0x9BDEFE2B, &IsLandmarkOf<0x13130> },
		{ 0xA7FF7CF0, &IsLandmarkOf<0x13320> },   // offices
		{ 0xE27B7EF6, &IsLandmarkOf<0x13330> },
		{ 0xC220B7D8, &IsLandmarkOf<0x14100> },   // farms, dirty industry, manufacturing, high tech
		{ 0x62D82695, &IsLandmarkOf<0x14200> },
		{ 0x68B3E5FD, &IsLandmarkOf<0x14300> },
		{ 0x954E20FE, &IsLandmarkOf<0x14400> },

		// Rail
		{ 0x3557F0A1, [](const Traits& t) { return Any(t, kRail) && Any(t, kFreightRail) && !IsPort(t); } },
		{ 0x35380C75, [](const Traits& t) { return IsRailOnly(t) && Any(t, kPassengerRail) && !Any(t, kMonorail, kBteHybridRail); } },
		{ 0x3A1D9854, [](const Traits& t) { return IsRailOnly(t) && Any(t, kMonorail) && !Any(t, kPassengerRail, kBteHybridRail); } },
		{ 0x2B294CC2, [](const Traits& t) { return IsRailOnly(t) && IsHybridRail(t); } },
		{ 0x39BA25C7, [](const Traits& t) { return IsRailOnly(t) && !Any(t, kPassengerRail, kFreightRail, kMonorail, kBus, kSubway); } },
		// Other transit
		{ 0x1FDDE184, [](const Traits& t) { return IsLocalTransit(t) && Any(t, kBus) && !Any(t, kSubway, kElevatedRail); } },
		{ 0x231A97D3, [](const Traits& t) { return IsLocalTransit(t) && Any(t, kSubway) && !Any(t, kElevatedRail) && !t.hasJobs; } },
		{ 0x244F77E1, [](const Traits& t) { return IsLocalTransit(t) && Any(t, kElevatedRail) && !IsGroundRail(t); } },
		{ 0x26B51B28, [](const Traits& t) { return IsLocalTransit(t) && IsGroundRail(t); } },
		{ 0x322C7959, &IsMultiModal },
		// Water transit
		{ 0x07047B22, [](const Traits& t) { return Any(t, kWaterTransit) && Any(t, kPassengerFerry, kCarFerry, kSeaport) && !Any(t, kAirport); } },
		{ kCanals, [](const Traits& t) { return Any(t, kWaterTransit, kPark) && IsCanal(t); } },
		{ 0x84D42CD6, [](const Traits& t) { return Any(t, kWaterTransit) && Any(t, kBteWaterfront) && !IsCanal(t) &&
			!Any(t, kPassengerFerry, kCarFerry, kSeaport); } },
		// Power: dirty, clean, other
		{ 0x4B465151, [](const Traits& t) { return Any(t, kPower) && IsPlant(t, { Coal, NaturalGas, Oil, Waste }); } },
		{ 0xCDE0316B, [](const Traits& t) { return Any(t, kPower) && IsPlant(t, { Hydrogen, Nuclear, Solar, Wind }); } },
		{ 0xD013F32D, [](const Traits& t) { return Any(t, kPower) && (t.powerPlantTypes.empty() || IsPlant(t, { Auxiliary })); } },
		// Police: small, large, deluxe
		{ 0x65D88585, [](const Traits& t) { return Any(t, kPolice) && Any(t, kPoliceSmall, kPoliceKiosk) && !Any(t, kPoliceLarge, kPoliceDeluxe); } },
		{ 0x7D6DC8BC, [](const Traits& t) { return Any(t, kPolice) && Any(t, kPoliceLarge) && !Any(t, kPoliceDeluxe); } },
		{ 0x8157CA0E, [](const Traits& t) { return Any(t, kPolice) && Any(t, kPoliceDeluxe); } },
		// Education
		{ 0x9FE5C428, [](const Traits& t) { return Any(t, kSchool) && Any(t, kElementary); } },
		{ 0xA08063D0, [](const Traits& t) { return Any(t, kSchool) && Any(t, kHighSchool, kPrivateSchool); } },
		{ 0xAC706063, [](const Traits& t) { return Any(t, kCollege); } },
		{ 0xAEDD9FAA, [](const Traits& t) { return Any(t, kLibrary, kMuseum); } },
		// Health: small, medium, large
		{ 0xB1F7AC5B, [](const Traits& t) { return IsOrdinaryHospital(t) && IsSmallHospital(t); } },
		{ 0xB7B594D6, [](const Traits& t) { return IsOrdinaryHospital(t) && !IsSmallHospital(t) && t.patients <= kManyPatients; } },
		{ 0xBC251B69, [](const Traits& t) { return Any(t, kHealth) && (t.patients > kManyPatients ||
			(Any(t, kHealthOther) && HasDepartment(t, kHealthDepartment))); } },
		// Landmarks. A courthouse that is a landmark is the Capitol, not a building of this city.
		{ kGovernment, [](const Traits& t) { return HasDepartment(t, kGovernmentDepartment) ||
			Any(t, kMayorHouse, kBureaucracy, kConvention, kStockExchange) || (Any(t, kCourthouse) && !Any(t, kLandmark)); } },
		{ kReligion, [](const Traits& t) { return Any(t, kWorship, kCemetery, kBteReligious); } },
		{ kEntertainment, [](const Traits& t) { return HasAny(t.queries, std::span(&kRadioStationQuery, 1)) || Any(t, kStadium, kOpera, kNightClub, kZoo, kStateFair,
			kCasino, kTelevision, kSgEntertainment, kBteEntertainment); } },
	};

	constexpr uint32_t kTheThreeOfLandmarks[] = { kGovernment, kReligion, kEntertainment };
	constexpr uint32_t kThoseOfParks[] = { kCanals, kReligion, kEntertainment };

	// The original menus and the occupant groups that put a building there. The game leaves water treatment plants out of the
	// waste menu (0x007F3A88). It also leaves plants that burn waste out of the power menu (0x007F3ADE), but the Submenus DLL does
	// not, and with the power plants they are easier to find.
	struct OriginalMenu
	{
		uint32_t id;
		std::array<uint32_t, 4> groups;              // 0: none
		uint32_t otherGroup;                         // a building with this group is not in the menu. 0: none
		std::span<const uint32_t> otherSubmenus;     // submenus of other menus that take a building away from this one
	};
	constexpr OriginalMenu kOriginalMenus[] = {
		{ MenuId::kRail, { kRail }, 0, {} },
		{ MenuId::kMiscTransit, { kMiscTransit }, 0, {} },
		{ MenuId::kAirport, { kAirport }, 0, {} },
		{ MenuId::kWaterTransit, { kWaterTransit }, 0, {} },
		{ MenuId::kPower, { kPower }, 0, {} },
		{ MenuId::kWater, { kWater }, 0, {} },
		{ MenuId::kGarbage, { kWaste }, kWater, {} },
		{ MenuId::kPolice, { kPolice, kJail }, 0, {} },
		{ MenuId::kFire, { kFire }, 0, {} },
		{ MenuId::kEducation, { kSchool, kCollege, kLibrary, kMuseum }, 0, {} },
		{ MenuId::kHealth, { kHealth }, 0, {} },
		{ MenuId::kLandmark, { kLandmark }, 0, {} },
		{ MenuId::kReward, { kReward }, 0, kTheThreeOfLandmarks },
		{ MenuId::kPark, { kPark }, 0, kThoseOfParks },
		{ MenuId::kFlora, {}, 0, {} },
		{ MenuId::kRoad, {}, 0, {} },
		{ MenuId::kHighway, {}, 0, {} },
		{ MenuId::kResidential, {}, 0, {} },
		{ MenuId::kCommercial, {}, 0, {} },
		{ MenuId::kIndustrial, {}, 0, {} },
	};

	bool IsZoneMenu(uint32_t id) { return id == MenuId::kResidential || id == MenuId::kCommercial || id == MenuId::kIndustrial; }

	// True when one of the submenus the building is in makes it superfluous in this original menu. It goes by where the submenu
	// is, so a plugin can move one; the Submenus DLL has fixed lists, which are the same for its own submenus.
	bool IsTakenAway(const OriginalMenu& menu, const std::vector<uint32_t>& submenus, const Traits& traits, const SubmenuTree& tree)
	{
		// A reward stays in its menu too, so the player finds what was just earned.
		if (menu.id == MenuId::kReward && traits.isConditional) return false;
		return std::any_of(submenus.begin(), submenus.end(), [&](uint32_t submenu)
		{
			const uint32_t root = tree.RootOf(submenu);
			return root == menu.id || (menu.id == MenuId::kLandmark && IsZoneMenu(root)) ||
				// A station for several means of transport has one submenu, for the rail menu and for the transit menu.
				(root == MenuId::kMiscTransit && menu.id == MenuId::kRail && IsMultiModal(traits)) ||
				std::find(menu.otherSubmenus.begin(), menu.otherSubmenus.end(), submenu) != menu.otherSubmenus.end();
		});
	}
}

bool Catalogue::IsOriginalMenu(uint32_t id)
{
	// The menus of the god tools have no buildings and no submenus.
	if (id == MenuId::kMountains || id == MenuId::kValleys || id == MenuId::kLevel || id == MenuId::kAnimals || id == MenuId::kDisasters) return true;
	return std::any_of(std::begin(kOriginalMenus), std::end(kOriginalMenus), [id](const OriginalMenu& menu) { return menu.id == id; });
}

void Catalogue::SubmenuTree::Add(Submenu submenu)
{
	if (IsOriginalMenu(submenu.id)) return;
	submenus_.emplace(submenu.id, std::move(submenu));   // the first one of a duplicate, as the game loads it
}

uint32_t Catalogue::SubmenuTree::RootOf(uint32_t id) const
{
	// A plugin can have a menu inside itself: no chain is longer than the number of menus.
	for (std::size_t steps = 0; steps <= submenus_.size(); ++steps)
	{
		if (IsOriginalMenu(id)) return id;
		const Submenu* const submenu = Find(id);
		if (!submenu) return 0;
		id = submenu->parent;
	}
	return 0;
}

const Catalogue::Submenu* Catalogue::SubmenuTree::Find(uint32_t id) const
{
	const auto found = submenus_.find(id);
	return found == submenus_.end() ? nullptr : &found->second;
}

std::vector<const Catalogue::Submenu*> Catalogue::SubmenuTree::In(std::span<const uint32_t> menus) const
{
	std::vector<const Submenu*> found;
	for (const auto& [id, submenu] : submenus_)
		if (std::find(menus.begin(), menus.end(), submenu.parent) != menus.end()) found.push_back(&submenu);
	std::stable_sort(found.begin(), found.end(), [](const Submenu* a, const Submenu* b) { return a->order < b->order; });
	return found;
}

bool Catalogue::SubmenuTree::IsInside(uint32_t menu, uint32_t ancestor) const
{
	for (std::size_t steps = 0; steps <= submenus_.size(); ++steps)
	{
		if (menu == ancestor) return true;
		const Submenu* const submenu = Find(menu);
		if (!submenu) return false;
		menu = submenu->parent;
	}
	return false;
}

void Catalogue::KeepMenusThatExist(std::vector<uint32_t>& menus, const SubmenuTree& tree)
{
	if (menus.empty()) return;
	const uint32_t first = menus.front();
	if (!IsOriginalMenu(first) && tree.IsReachable(first)) menus = { first };
	else std::erase_if(menus, [](uint32_t menu) { return !IsOriginalMenu(menu); });
}

std::vector<uint32_t> Catalogue::MenusOf(const Traits& traits, const SubmenuTree& tree)
{
	std::vector<uint32_t> menus;
	for (const uint32_t asked : traits.submenus)
		if (tree.IsReachable(asked) && std::find(menus.begin(), menus.end(), asked) == menus.end()) menus.push_back(asked);
	if (!menus.empty()) return menus;

	for (const Rule& rule : kRules) if (tree.IsReachable(rule.submenu) && rule.fits(traits)) menus.push_back(rule.submenu);
	const std::vector<uint32_t> submenus = menus;
	for (const OriginalMenu& menu : kOriginalMenus)
	{
		const bool belongs = !(menu.otherGroup != 0 && Any(traits, menu.otherGroup)) && std::any_of(menu.groups.begin(), menu.groups.end(), [&](uint32_t group) { return group != 0 && Any(traits, group); });
		if (belongs && !IsTakenAway(menu, submenus, traits, tree)) menus.push_back(menu.id);
	}
	return menus;
}
