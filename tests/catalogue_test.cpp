// Tests of src/catalogue/CatalogueModel.cpp. Build: see the "windows" job of .github/workflows/tests.yml.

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

	Building Make(const char* name, uint32_t group, uint32_t order, uint32_t cost)
	{
		Building building;
		building.name = name;
		building.order = order;
		building.cost = cost;
		building.categories = CategoryBits(std::span(&group, 1));
		Prepare(building);
		return building;
	}

	using Found = std::vector<std::size_t>;

	void TestCategories()
	{
		const auto categories = Categories();
		for (std::size_t n = 0; n < categories.size(); ++n)
			Check(static_cast<std::size_t>(categories[n].category) == n, "the table has the order of the enum");
		const uint32_t house[] = { 0x1000, 0x11010 };
		Check(CategoryBits(house) == 0, "other groups are not in the menus");
		const uint32_t both[] = { 0x1503, 0x150B };
		const uint32_t expected = 1u | 1u << static_cast<uint32_t>(Category::Education) | 1u << static_cast<uint32_t>(Category::Rewards);
		Check(CategoryBits(both) == expected, "a building can be in two categories, and is always in All");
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
		std::vector<Building> buildings = { Make("Large Police Station", 0x1501, 2, 500), Make("Police Station", 0x1500, 3, 150),
			Make("Fire Station", 0x1502, 1, 400), Make("\xC3\x89" "cole de police", 0x1503, 1, 90) };
		Check(Find(buildings, Category::All, "") == Found{ 3, 2, 0, 1 }, "the order of the menu, then the cost");
		Check(Find(buildings, Category::Police, "") == Found{ 0, 1 }, "one category");
		Check(Find(buildings, Category::All, "police") == Found{ 1, 3, 0 }, "names that begin with the word come first");
		Check(Find(buildings, Category::All, " station  POL ") == Found{ 0, 1 }, "every word, in any order");
		Check(Find(buildings, Category::All, "ecole") == Found{ 3 }, "without the accent");
		Check(Find(buildings, Category::Fire, "police").empty(), "nothing");
		buildings[1].availability = Availability::Hidden;
		buildings[0].availability = Availability::NotYet;
		Check(Find(buildings, Category::Police, "") == Found{ 0 }, "what the game hides is not shown, what is not available yet is");
	}
}

int main()
{
	TestCategories();
	TestTexts();
	TestAvailability();
	TestFind();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
