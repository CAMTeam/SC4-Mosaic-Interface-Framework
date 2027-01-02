// What the player can choose in the window of the buildings: buildings, networks and plants, their categories and the search.
// No game and no ImGui here, so the tests can run it.
#pragma once
#include "catalogue/Submenus.h"
#include "city/CityTexts.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Catalogue
{
	// The order of kCategories in CatalogueModel.cpp.
	enum class Category : uint32_t
	{
		All, Roads, Highways, Rail, Transit, Airports, Seaports, Power, Water, Waste, Police, Fire, Education, Health, Landmarks,
		Rewards, Parks, Plants, Mountains, Valleys, Level, Animals, Disasters
	};

	// Categories that are in the window together.
	enum class Shelf { City, Terrain, Disasters };

	struct CategoryInfo
	{
		Category category;
		City::Text label;
		std::string_view icon;
		std::span<const uint32_t> menus;   // the original menus that it shows; empty for All
		Shelf shelf = Shelf::City;
	};

	std::span<const CategoryInfo> Categories();
	const CategoryInfo& InfoOf(Category category);
	// The title of the window.
	City::Text TitleOf(Shelf shelf);

	enum class Availability { Available, NotYet, AlreadyBuilt, LimitReached, Forbidden };

	// What the game says about a building with conditions.
	struct Conditions
	{
		bool forbidden = false;             // by an ordinance
		bool alreadyBuilt = false;          // and allowed only once
		std::optional<uint32_t> ferries;    // of a ferry terminal: how many of its kind the city has
		bool needsToBeEarned = false;
		bool earned = false;
		bool secret = false;                // not in the original menus, even when it is earned
		bool everythingUnlocked = false;    // the cheat of the game
	};
	constexpr uint32_t kMostFerries = 16;   // of one kind, 0x007F04F5
	// The rules of the original menus.
	Availability AvailabilityOf(const Conditions& conditions);
	bool IsSecret(const Conditions& conditions);

	// What the game does with the ID of an item.
	enum class Use { Building, Network, Plant, Terrain, Disaster };

	struct Item
	{
		Use use = Use::Building;
		uint32_t type = 0;     // instance of its exemplar
		uint32_t id = 0;       // what the tool needs; of a building: its lot
		uint32_t icon = 0;
		uint32_t cost = 0;     // only of a building
		int32_t order = 0;     // its place in the original menu; the game compares it with its sign (0x0040F091)
		std::vector<uint32_t> menus;
		Availability availability = Availability::Available;
		bool isSecret = false;
		bool shownInSubmenus = false;   // there even when it is secret
		std::string name;
		std::string description;
		std::string searchName;   // made by Prepare
	};

	// Lower case without accents, for comparing.
	std::string Fold(std::string_view utf8);
	// Old plugins have texts that are not UTF-8: they are read as Windows-1252.
	std::string ToUtf8(std::string_view text);
	// Without the line breaks of texts that the original shows in a narrow window.
	std::string OneLine(std::string_view text);

	// Puts the values of an item into its text, as the game does (0x0078EAC0): "#m:ea54d286#" is its property 0xEA54D286 as
	// money, and "#d:27812852#" a plain number. `valueOf` writes one; without an answer the text stays as it is.
	std::string FillValues(std::string_view text, const std::function<std::optional<std::string>(uint32_t property, bool isMoney)>& valueOf);

	void Prepare(Item& item);

	// Everything there is to choose.
	struct Content
	{
		std::vector<Item> items;
		SubmenuTree submenus;
	};

	// What the window shows.
	struct Found
	{
		std::vector<const Submenu*> submenus;
		std::vector<std::size_t> items;   // indexes
	};

	// Without a query: the submenus and items of a category, or of one submenu (0: none), in the order of the original menus.
	// A submenu with nothing to show is left out. With a query: every item of the category or the submenu, and of what is inside,
	// whose name has every word of the query. Names that begin with it come first. All has no submenus.
	Found Find(const Content& content, Category category, uint32_t submenu, std::string_view query);
}
