// Tests of src/catalogue/CatalogueModel.cpp and Submenus.cpp. Build: see the "windows" job of .github/workflows/tests.yml.

#include "catalogue/CatalogueModel.h"

#include <algorithm>
#include <cstdio>

using namespace Catalogue;

namespace
{
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		if (ok) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	Item Make(const char* name, std::vector<uint32_t> menus, int32_t order)
	{
		Item item;
		item.name = name;
		item.menus = std::move(menus);
		item.order = order;
		Prepare(item);
		return item;
	}

	using Indexes = std::vector<std::size_t>;
	using Menus = std::vector<uint32_t>;

	constexpr uint32_t kPassengerRail = 0x35380C75, kBus = 0x1FDDE184, kSmallPolice = 0x65D88585, kReligion = 0x26EB3057;
	constexpr uint32_t kShops = 0x11BF1CA9, kStations = 0x322C7959, kOwn = 0x12345678, kInside = 0x23456789;

	SubmenuTree Tree()
	{
		SubmenuTree tree;
		tree.Add({ kPassengerRail, MenuId::kRail, 0, 2, "Passenger rail", "" });
		tree.Add({ kBus, MenuId::kMiscTransit, 0, 1, "Bus", "" });
		tree.Add({ kStations, MenuId::kMiscTransit, 0, 2, "Large stations", "" });
		tree.Add({ kSmallPolice, MenuId::kPolice, 0, 1, "Small", "" });
		tree.Add({ kReligion, MenuId::kLandmark, 0, 1, "Churches", "" });
		tree.Add({ kShops, MenuId::kCommercial, 0, 1, "Shops", "" });
		tree.Add({ kInside, kOwn, 0, 1, "Inside", "" });
		tree.Add({ kOwn, MenuId::kPark, 0, 1, "Plugin", "" });
		return tree;
	}

	void TestCategories()
	{
		const auto categories = Categories();
		for (std::size_t n = 0; n < categories.size(); ++n)
		{
			Check(static_cast<std::size_t>(categories[n].category) == n, "the table has the order of the enum");
			for (const uint32_t menu : categories[n].menus) Check(IsOriginalMenu(menu), "a category shows original menus");
			Check(&InfoOf(categories[n].category) == &categories[n], "found by its name");
		}

		Content content;
		for (const auto& [use, menu] : { std::pair(Use::Terrain, MenuId::kMountains), std::pair(Use::Disaster, MenuId::kDisasters), std::pair(Use::Network, MenuId::kRoad) })
		{
			Item item;
			item.use = use;
			item.menus = { menu };
			item.name = "x";
			Prepare(item);
			content.items.push_back(item);
		}
		Check(Find(content, Category::All, 0, "").items == std::vector<std::size_t>{ 2 }, "disasters are not among the buildings");
		Check(Find(content, Category::Disasters, 0, "").items == std::vector<std::size_t>{ 1 } && Find(content, Category::Mountains, 0, "x").items == std::vector<std::size_t>{ 0 }, "they are in their own");
	}

	void TestTree()
	{
		SubmenuTree tree = Tree();
		Check(tree.RootOf(kInside) == MenuId::kPark, "a submenu in a submenu");
		Check(tree.RootOf(MenuId::kFire) == MenuId::kFire, "an original menu is its own root");
		Check(!tree.IsReachable(0x99), "unknown");
		tree.Add({ 1, 2, 0, 0, "", "" });
		tree.Add({ 2, 1, 0, 0, "", "" });
		Check(!tree.IsReachable(1) && !tree.IsInside(1, MenuId::kPark), "two submenus inside each other");
		tree.Add({ 7, 8, 0, 0, "", "" });
		Check(!tree.IsReachable(7), "the menu around it is missing");
		tree.Add({ kBus, MenuId::kPark, 0, 0, "", "" });
		Check(tree.RootOf(kBus) == MenuId::kMiscTransit, "the first of a duplicate counts");
		tree.Add({ MenuId::kFire, MenuId::kPark, 0, 0, "", "" });
		Check(tree.RootOf(MenuId::kFire) == MenuId::kFire, "a plugin cannot move an original menu");
	}

	Menus Of(std::vector<uint32_t> groups, std::vector<uint32_t> submenus = {})
	{
		Traits traits;
		traits.groups = std::move(groups);
		traits.submenus = std::move(submenus);
		return MenusOf(traits, Tree());
	}

	void TestMenusOf()
	{
		Check(Of({ 0x1000, 0x11010 }).empty(), "a house is in no menu");
		Check(Of({ 0x1502 }) == Menus{ MenuId::kFire }, "no submenu for it");
		Check(Of({ 0x1500, 0x150E }) == Menus{ kSmallPolice }, "a submenu that fills itself, and then not in the original menu");
		Check(Of({ 0x1500, 0x150D }) == Menus{ MenuId::kPolice }, "its submenu is not installed");
		Check(Of({ 0x1500, 0x150E }, { kOwn }) == Menus{ kOwn }, "the plugin asks for another menu");
		Check(Of({ 0x1500, 0x150E }, { 0x99 }) == Menus{ kSmallPolice }, "the plugin asks for one that does not exist");
		Check(Of({ 0x1006 }, { kOwn, MenuId::kPark, kOwn }) == Menus{ kOwn, MenuId::kPark }, "both, once each");
		Check(Of({ 0x1300, 0x1305 }) == Menus{ kPassengerRail }, "a station of trains");
		Check(Of({ 0x1300, 0x130A, 0x1303, 0x1305 }) == Menus{ kStations }, "a station for everything is in its submenu only");
		Check(Of({ 0x1300, 0x1305, 0x1508 }) == Menus{ MenuId::kRail, MenuId::kAirport }, "the station of an airport");
		Check(Of({ 0x1006, 0x1700 }) == Menus{ kReligion }, "a cemetery leaves the parks");

		Traits reward;
		reward.groups = { 0x150B, 0x1907 };
		Check(MenusOf(reward, Tree()) == Menus{ kReligion }, "a church");
		reward.isConditional = true;
		Check(MenusOf(reward, Tree()) == Menus{ kReligion, MenuId::kReward }, "one to be earned stays with the rewards too");
		Traits shop;
		shop.groups = { 0x150A, 0x13110 };
		Check(MenusOf(shop, Tree()) == Menus{ MenuId::kLandmark }, "a landmark without jobs");
		shop.hasJobs = true;
		Check(MenusOf(shop, Tree()) == Menus{ kShops }, "with jobs");
	}

	// Every submenu that fills itself: a building for it, and one that is almost the same but not for it.
	struct RuleCase
	{
		uint32_t submenu;
		uint32_t parent;
		Traits fits;
		Traits doesNot;
	};

	Traits With(std::vector<uint32_t> groups, void (*change)(Traits&) = nullptr)
	{
		Traits traits;
		traits.groups = std::move(groups);
		if (change) change(traits);
		return traits;
	}

	void TestRules()
	{
		const auto jobs = [](Traits& t) { t.hasJobs = true; };
		const auto low = [](Traits& t) { t.height = 15.0f; };
		const auto high = [](Traits& t) { t.height = 20.0f; };
		const auto many = [](Traits& t) { t.patients = 20001; };
		using namespace MenuId;
		std::vector<RuleCase> cases = {
			{ 0x3557F0A1, kRail, With({ 0x1300, 0x1306 }), With({ 0x1300, 0x1306, 0x1509 }) },
			{ 0x35380C75, kRail, With({ 0x1300, 0x1305 }), With({ 0x1300, 0x1305, 0x1307 }) },
			{ 0x3A1D9854, kRail, With({ 0x1300, 0x1307 }), With({ 0x1300, 0x1307, 0xB5C00DFA }) },
			{ 0x2B294CC2, kRail, With({ 0x1300, 0x1307, 0x1305 }), With({ 0x1300, 0x1307 }) },
			{ 0x39BA25C7, kRail, With({ 0x1300 }), With({ 0x1300, 0x1301 }) },
			{ 0x1FDDE184, kMiscTransit, With({ 0x130A, 0x1301 }), With({ 0x130A, 0x1301, 0x1302 }) },
			{ 0x231A97D3, kMiscTransit, With({ 0x130A, 0x1302 }), With({ 0x130A, 0x1302 }, jobs) },
			{ 0x244F77E1, kMiscTransit, With({ 0x130A, 0x1303 }, high), With({ 0x130A, 0x1303 }, low) },
			{ 0x26B51B28, kMiscTransit, With({ 0x130A, 0x1303 }, low), With({ 0x130A, 0x1303 }) },
			{ 0x322C7959, kMiscTransit, With({ 0x130A, 0x1303, 0x1305 }), With({ 0x130A, 0x1303, 0x1305, 0x1508 }) },
			{ 0x07047B22, kWaterTransit, With({ 0x1519, 0x1309 }), With({ 0x1519 }) },
			{ 0x03C6629C, kWaterTransit, With({ 0x1519, 0xB5C00DD8 }), With({ 0xB5C00DD8 }) },
			{ 0x84D42CD6, kWaterTransit, With({ 0x1519, 0xB5C00DD6 }), With({ 0x1519, 0xB5C00DD6, 0x1509 }) },
			{ 0x4B465151, kPower, With({ 0x1400 }, [](Traits& t) { t.powerPlantTypes = { 1 }; }), With({ 0x1400 }, [](Traits& t) { t.powerPlantTypes = { 5 }; }) },
			{ 0xCDE0316B, kPower, With({ 0x1400 }, [](Traits& t) { t.powerPlantTypes = { 9 }; }), With({ 0x1400 }) },
			{ 0xD013F32D, kPower, With({ 0x1400 }), With({ 0x1400 }, [](Traits& t) { t.powerPlantTypes = { 0 }; }) },
			{ 0x65D88585, kPolice, With({ 0x1500, 0x1516 }), With({ 0x1500, 0x1516, 0x150D }) },
			{ 0x7D6DC8BC, kPolice, With({ 0x1500, 0x150D }), With({ 0x1500, 0x150D, 0x1515 }) },
			{ 0x8157CA0E, kPolice, With({ 0x1500, 0x1515 }), With({ 0x1515 }) },
			{ 0x9FE5C428, kEducation, With({ 0x1503, 0x150F }), With({ 0x1503 }) },
			{ 0xA08063D0, kEducation, With({ 0x1503, 0x1514 }), With({ 0x1514 }) },
			{ 0xAC706063, kEducation, With({ 0x1504 }), With({ 0x1503 }) },
			{ 0xAEDD9FAA, kEducation, With({ 0x1506 }), With({ 0x1504 }) },
			{ 0xB1F7AC5B, kHealth, With({ 0x1507, 0x1513 }), With({ 0x1507, 0x1513, 0x1904 }) },
			{ 0xB7B594D6, kHealth, With({ 0x1507, 0x1513, 0x151A }), With({ 0x1507, 0x1513, 0x151A }, many) },
			{ 0xBC251B69, kHealth, With({ 0x1507 }, many), With({ 0x1507, 0x151C }) },
			{ 0xBC251B69, kHealth, With({ 0x1507, 0x151C }, [](Traits& t) { t.departments = { 0xAA538CB3 }; }), With({ 0x1507 }) },
			{ 0x9FAF7A3B, kLandmark, With({ 0x1511 }), With({ 0x1511, 0x150A }) },
			{ 0x9FAF7A3B, kLandmark, With({ 0x1006 }, [](Traits& t) { t.departments = { 0xEA59717A }; }), With({ 0x1006 }) },
			{ 0x26EB3057, kLandmark, With({ 0x1907 }), With({ 0x1906 }) },
			{ 0xBE9FDA0C, kLandmark, With({ 0x1906 }), With({ 0x1907 }) },
			{ 0xBE9FDA0C, kLandmark, With({}, [](Traits& t) { t.queries = { 0x0A8B9C43 }; }), With({}) },
		};
		const std::pair<uint32_t, uint32_t> zones[] = { { 0x93DADFE9, 0x11010 }, { 0x984E5034, 0x11020 }, { 0x9F83F133, 0x11030 },
			{ 0x11BF1CA9, 0x13110 }, { 0x24C43253, 0x13120 }, { 0x9BDEFE2B, 0x13130 }, { 0xA7FF7CF0, 0x13320 }, { 0xE27B7EF6, 0x13330 },
			{ 0xC220B7D8, 0x14100 }, { 0x62D82695, 0x14200 }, { 0x68B3E5FD, 0x14300 }, { 0x954E20FE, 0x14400 } };
		for (const auto& [submenu, group] : zones) cases.push_back({ submenu, kResidential, With({ 0x150A, group }, jobs), With({ group }, jobs) });

		for (const RuleCase& rule : cases)
		{
			SubmenuTree tree;
			tree.Add({ rule.submenu, rule.parent, 0, 0, "", "" });
			char name[32];
			std::snprintf(name, sizeof(name), "submenu %08X", rule.submenu);
			const auto has = [&](const Traits& traits) { const Menus menus = MenusOf(traits, tree); return std::count(menus.begin(), menus.end(), rule.submenu) == 1; };
			Check(has(rule.fits), name);
			Check(!has(rule.doesNot), name);
		}
	}

	void TestWaste()
	{
		Check(Of({ 0x1401, 0x1402 }) == Menus{ MenuId::kWater }, "a treatment plant is not with the waste");
		Check(Of({ 0x1400, 0x1402 }) == Menus{ MenuId::kPower, MenuId::kGarbage }, "a plant that burns waste is in both");
	}

	void TestMenuItems()
	{
		const SubmenuTree tree = Tree();
		const auto kept = [&](Menus menus) { KeepMenusThatExist(menus, tree); return menus; };
		Check(kept({ kOwn, MenuId::kRoad }) == Menus{ kOwn }, "in its submenu only");
		Check(kept({ 0x99, MenuId::kRoad }) == Menus{ MenuId::kRoad }, "its submenu is missing");
		Check(kept({ MenuId::kRoad, MenuId::kHighway }) == Menus{ MenuId::kRoad, MenuId::kHighway }, "without a submenu");
		Check(kept({}).empty() && kept({ 0x99 }).empty(), "in no menu");
	}

	void TestTexts()
	{
		Check(Fold("\xC3\x89" "COLE \xC3\xA0 \xC3\xB1") == "ecole a n", "accents and capitals");
		Check(Fold("\xC3\x97") == "\xC3\x97", "a sign that is not a letter stays");
		Check(Fold("\xC3") == "\xC3", "a cut character at the end");
		Check(ToUtf8("\xC3\xA9") == "\xC3\xA9", "UTF-8 stays");
		Check(ToUtf8("caf\xE9") == "caf\xC3\xA9", "Latin-1");
		Check(ToUtf8("\x80 \x92") == "\xE2\x82\xAC \xE2\x80\x99", "the signs that only Windows-1252 has");
	}

	void TestValues()
	{
		const auto valueOf = [](uint32_t property, bool isMoney) -> std::optional<std::string> {
			if (property == 0xEA54D286) return isMoney ? "$250" : "250";
			if (property == 0x27812852) return "3,000";
			return {}; };
		Check(FillValues("Monthly Cost: #m:ea54d286#\n#d:27812852# MWh", valueOf) == "Monthly Cost: $250\n3,000 MWh", "money and a number");
		Check(FillValues("#D:EA54D286#", valueOf) == "250", "capital letters");
		Check(FillValues("#m:11111111# #City# #1 #m:ea54d28# #m:ea54d28x# 50#", valueOf) == "#m:11111111# #City# #1 #m:ea54d28# #m:ea54d28x# 50#", "everything else stays");
		Check(FillValues("#", valueOf) == "#" && FillValues("", valueOf).empty(), "short texts");
	}

	void TestAvailability()
	{
		Conditions reward;
		Check(AvailabilityOf(reward) == Availability::Available, "a building without conditions");
		reward.needsToBeEarned = true;
		Check(AvailabilityOf(reward) == Availability::NotYet, "not earned");
		reward.secret = true;
		Check(AvailabilityOf(reward) == Availability::NotYet && IsSecret(reward), "not earned and secret");
		reward.everythingUnlocked = true;
		Check(AvailabilityOf(reward) == Availability::Available && !IsSecret(reward), "the cheat");
		reward.alreadyBuilt = true;
		Check(AvailabilityOf(reward) == Availability::AlreadyBuilt, "only one, also with the cheat");
		Conditions earned;
		earned.needsToBeEarned = earned.earned = true;
		Check(AvailabilityOf(earned) == Availability::Available, "earned");
		earned.secret = true;
		Check(AvailabilityOf(earned) == Availability::Available && IsSecret(earned), "a secret one can be earned, for the submenus");
		Conditions nuclear;
		nuclear.forbidden = nuclear.everythingUnlocked = true;
		Check(AvailabilityOf(nuclear) == Availability::Forbidden, "the nuclear free zone");
		Conditions ferry;
		ferry.ferries = 15;
		Check(AvailabilityOf(ferry) == Availability::Available, "one more ferry terminal");
		ferry.ferries = 16;
		Check(AvailabilityOf(ferry) == Availability::LimitReached, "too many ferry terminals");
	}

	void TestFind()
	{
		Content content;
		content.submenus = Tree();
		content.items = { Make("Large Police Station", { MenuId::kPolice }, 2), Make("Police Station", { kSmallPolice }, 3),
			Make("Fire Station", { MenuId::kFire }, 1), Make("\xC3\x89" "cole de police", { MenuId::kEducation }, 1),
			Make("Broken", {}, 0) };
		const auto find = [&](Category category, uint32_t submenu, std::string_view query) { return Find(content, category, submenu, query).items; };
		Check(find(Category::All, 0, "") == Indexes{ 3, 2, 0, 1 }, "the order of the menu; what is in no menu is left out");
		Check(find(Category::Police, 0, "") == Indexes{ 0 }, "what is in the submenu is only there");
		Check(find(Category::Police, kSmallPolice, "") == Indexes{ 1 }, "the submenu");
		Check(find(Category::Police, 0, "station") == Indexes{ 0, 1 }, "the search looks into the submenus");
		Check(find(Category::All, 0, "police") == Indexes{ 1, 3, 0 }, "names that begin with the word come first");
		Check(find(Category::All, 0, " station  POL ") == Indexes{ 0, 1 }, "every word, in any order");
		Check(find(Category::All, 0, "ecole") == Indexes{ 3 }, "without the accent");
		Check(find(Category::Fire, 0, "police").empty(), "nothing");

		const auto submenus = [&](Category category, uint32_t submenu, std::string_view query) { return Find(content, category, submenu, query).submenus; };
		Check(submenus(Category::Police, 0, "").size() == 1, "a submenu with something in it");
		Check(submenus(Category::Parks, 0, "").empty(), "an empty submenu is not shown");
		Check(submenus(Category::Police, 0, "x").empty() && submenus(Category::All, 0, "").empty(), "no submenus in a search and in All");
		content.items.push_back(Make("Slide", { kInside }, 1));
		Check(submenus(Category::Parks, 0, "").size() == 1 && submenus(Category::Parks, kOwn, "").size() == 1, "a full submenu in another one");

		content.items[1].isSecret = true;
		content.items[0].availability = Availability::NotYet;
		Check(find(Category::Police, 0, "station") == Indexes{ 0 }, "what the game hides is not shown, what is not available yet is");
		Check(submenus(Category::Police, 0, "").empty(), "only hidden things: as good as empty");
		content.items[3].availability = Availability::Forbidden;
		Check(find(Category::All, 0, "ecole").empty(), "what an ordinance forbids is not shown");
		content.items[1].shownInSubmenus = true;
		Check(find(Category::Police, kSmallPolice, "") == Indexes{ 1 }, "a plugin can show it in submenus");
		content.items[2].order = -5;
		Check(find(Category::All, 0, "").front() == 2, "an order below zero comes first");
	}
}

int main()
{
	Check(OneLine("Total\r\nGarbage") == "Total Garbage", "one line");
	TestCategories();
	Check(TitleOf(Shelf::City) == City::Text::Civic && TitleOf(Shelf::Terrain) == City::Text::Terraform && TitleOf(Shelf::Disasters) == City::Text::Disasters, "title");
	TestTree();
	TestMenusOf();
	TestRules();
	TestWaste();
	TestMenuItems();
	TestTexts();
	TestValues();
	TestAvailability();
	TestFind();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
