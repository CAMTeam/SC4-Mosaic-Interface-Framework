// Tests of src/catalogue/CatalogueModel.cpp and Submenus.cpp. Build: see the "windows" job of .github/workflows/tests.yml.

#include "catalogue/CatalogueModel.h"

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

	Item Make(const char* name, std::vector<uint32_t> menus, uint32_t order)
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
		}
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

	void TestStationHeight()
	{
		SubmenuTree tree;
		tree.Add({ 0x244F77E1, MenuId::kMiscTransit, 0, 1, "Elevated rail", "" });
		tree.Add({ 0x26B51B28, MenuId::kMiscTransit, 0, 2, "Ground light rail", "" });
		Traits station;
		station.groups = { 0x130A, 0x1303 };
		Check(MenusOf(station, tree) == Menus{ 0x244F77E1 }, "without a height");
		station.height = 15.0f;
		Check(MenusOf(station, tree) == Menus{ 0x26B51B28 }, "low");
		station.height = 20.0f;
		Check(MenusOf(station, tree) == Menus{ 0x244F77E1 }, "high");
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

	void TestAvailability()
	{
		Conditions reward;
		Check(AvailabilityOf(reward) == Availability::Available, "a building without conditions");
		reward.needsToBeEarned = true;
		Check(AvailabilityOf(reward) == Availability::NotYet, "not earned");
		reward.secret = true;
		Check(AvailabilityOf(reward) == Availability::Hidden, "not earned and secret");
		reward.everythingUnlocked = true;
		Check(AvailabilityOf(reward) == Availability::Available, "the cheat");
		reward.alreadyBuilt = true;
		Check(AvailabilityOf(reward) == Availability::AlreadyBuilt, "only one, also with the cheat");
		Conditions earned;
		earned.needsToBeEarned = earned.earned = true;
		Check(AvailabilityOf(earned) == Availability::Available, "earned");
		earned.secret = true;
		Check(AvailabilityOf(earned) == Availability::Hidden, "secret comes before earned");
		Conditions nuclear;
		nuclear.forbidden = nuclear.everythingUnlocked = true;
		Check(AvailabilityOf(nuclear) == Availability::Hidden, "the nuclear free zone");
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

		content.items[1].availability = Availability::Hidden;
		content.items[0].availability = Availability::NotYet;
		Check(find(Category::Police, 0, "station") == Indexes{ 0 }, "what the game hides is not shown, what is not available yet is");
		Check(submenus(Category::Police, 0, "").empty(), "only hidden things: as good as empty");
		content.items[1].shownInSubmenus = true;
		Check(find(Category::Police, kSmallPolice, "") == Indexes{ 1 }, "a plugin can show it in submenus");
	}
}

int main()
{
	TestCategories();
	TestTree();
	TestMenusOf();
	TestStationHeight();
	TestTexts();
	TestAvailability();
	TestFind();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
