// The buildings the player can place: their categories and the search. No game and no ImGui here, so the tests can run it.
#pragma once
#include "city/CityTexts.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Catalogue
{
	// The order of kCategories in CatalogueModel.cpp.
	enum class Category : uint32_t
	{
		All, Power, Water, Waste, Police, Fire, Education, Health, Transit, Airports, Seaports, Parks, Landmarks, Rewards
	};

	struct CategoryInfo
	{
		Category category;
		City::Text label;
		std::string_view icon;
		std::span<const uint32_t> occupantGroups;   // empty for All
	};

	std::span<const CategoryInfo> Categories();

	// One bit for each category that has one of these occupant groups. 0: not a building of the menus.
	uint32_t CategoryBits(std::span<const uint32_t> occupantGroups);

	enum class Availability { Available, NotYet, AlreadyBuilt, Hidden };

	// What the game says about a building with conditions.
	struct Conditions
	{
		bool forbidden = false;             // by an ordinance
		bool alreadyBuilt = false;          // and allowed only once
		bool needsToBeEarned = false;
		bool earned = false;
		bool secret = false;                // not shown, even when it is earned
		bool everythingUnlocked = false;    // the cheat of the game
	};
	// The rules of the original menus.
	Availability AvailabilityOf(const Conditions& conditions);

	struct Building
	{
		uint32_t type = 0;     // instance of its exemplar
		uint32_t lot = 0;      // what the placement tool needs
		uint32_t icon = 0;
		uint32_t cost = 0;
		uint32_t order = 0;    // its place in the original menu
		uint32_t categories = 0;
		Availability availability = Availability::Available;
		std::string name;
		std::string description;
		std::string searchName;   // made by Prepare
	};

	// Lower case without accents, for comparing.
	std::string Fold(std::string_view utf8);
	// Old plugins have texts that are not UTF-8: they are read as Windows-1252.
	std::string ToUtf8(std::string_view text);

	void Prepare(Building& building);
	// The buildings of a category whose name has every word of `query`, as indexes. Without a query they are in the order of
	// the original menus; with one, names that begin with it come first.
	std::vector<std::size_t> Find(std::span<const Building> buildings, Category category, std::string_view query);
}
