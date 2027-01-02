#include "catalogue/CatalogueModel.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <set>
#include <tuple>
#include <utility>

namespace
{
	using namespace Catalogue;
	using City::Text;

	constexpr uint32_t kRoads[] = { MenuId::kRoad };
	constexpr uint32_t kHighways[] = { MenuId::kHighway };
	constexpr uint32_t kRail[] = { MenuId::kRail };
	constexpr uint32_t kTransit[] = { MenuId::kMiscTransit };
	constexpr uint32_t kAirports[] = { MenuId::kAirport };
	constexpr uint32_t kSeaports[] = { MenuId::kWaterTransit };
	constexpr uint32_t kPower[] = { MenuId::kPower };
	constexpr uint32_t kWater[] = { MenuId::kWater };
	constexpr uint32_t kWaste[] = { MenuId::kGarbage };
	constexpr uint32_t kPolice[] = { MenuId::kPolice };
	constexpr uint32_t kFire[] = { MenuId::kFire };
	constexpr uint32_t kEducation[] = { MenuId::kEducation };
	constexpr uint32_t kHealth[] = { MenuId::kHealth };
	// The submenus of the zones have landmarks with homes and jobs.
	constexpr uint32_t kLandmarks[] = { MenuId::kLandmark, MenuId::kResidential, MenuId::kCommercial, MenuId::kIndustrial };
	constexpr uint32_t kRewards[] = { MenuId::kReward };
	constexpr uint32_t kParks[] = { MenuId::kPark };
	constexpr uint32_t kPlants[] = { MenuId::kFlora };
	constexpr uint32_t kMountains[] = { MenuId::kMountains };
	constexpr uint32_t kValleys[] = { MenuId::kValleys };
	constexpr uint32_t kLevel[] = { MenuId::kLevel };
	constexpr uint32_t kAnimals[] = { MenuId::kAnimals };
	constexpr uint32_t kDisasters[] = { MenuId::kDisasters };

	constexpr CategoryInfo kCategories[] = {
		{ Category::All, Text::AllBuildings, "civic", {} },
		{ Category::Roads, Text::Roads, "roads", kRoads },
		{ Category::Highways, Text::Highways, "highway", kHighways },
		{ Category::Rail, Text::Rail, "rail", kRail },
		{ Category::Transit, Text::Stations, "transit", kTransit },
		{ Category::Airports, Text::Airports, "airport", kAirports },
		{ Category::Seaports, Text::Seaports, "seaport", kSeaports },
		{ Category::Power, Text::PowerPlants, "utilities", kPower },
		{ Category::Water, Text::WaterBuildings, "water", kWater },
		{ Category::Waste, Text::WasteBuildings, "waste", kWaste },
		{ Category::Police, Text::Police, "police", kPolice },
		{ Category::Fire, Text::Fire, "fire", kFire },
		{ Category::Education, Text::Education, "education", kEducation },
		{ Category::Health, Text::Health, "health", kHealth },
		{ Category::Landmarks, Text::Landmarks, "landmark", kLandmarks },
		{ Category::Rewards, Text::Rewards, "reward", kRewards },
		{ Category::Parks, Text::Parks, "landscape", kParks },
		{ Category::Plants, Text::Plants, "plants", kPlants },
		{ Category::Mountains, Text::Mountains, "raise", kMountains, Shelf::Terrain },
		{ Category::Valleys, Text::Valleys, "valley", kValleys, Shelf::Terrain },
		{ Category::Level, Text::LevelTerrain, "level", kLevel, Shelf::Terrain },
		{ Category::Animals, Text::Animals, "animals", kAnimals, Shelf::Terrain },
		{ Category::Disasters, Text::Disasters, "disasters", kDisasters, Shelf::Disasters },
	};

	bool IsContinuation(unsigned char byte) { return (byte & 0xC0) == 0x80; }

	// The length of the UTF-8 character at `at`, 0 if there is none.
	std::size_t CharacterLength(std::string_view text, std::size_t at)
	{
		const unsigned char first = static_cast<unsigned char>(text[at]);
		const std::size_t length = first < 0x80 ? 1 : first >= 0xC2 && first < 0xE0 ? 2 : first >= 0xE0 && first < 0xF0 ? 3 :
			first >= 0xF0 && first < 0xF5 ? 4 : 0;
		if (length == 0 || at + length > text.size()) return 0;
		for (std::size_t n = 1; n < length; ++n) if (!IsContinuation(static_cast<unsigned char>(text[at + n]))) return 0;
		return length;
	}

	bool IsUtf8(std::string_view text)
	{
		for (std::size_t at = 0; at < text.size();)
		{
			const std::size_t length = CharacterLength(text, at);
			if (length == 0) return false;
			at += length;
		}
		return true;
	}

	void AppendUtf8(std::string& text, uint32_t character)
	{
		if (character < 0x80) text += static_cast<char>(character);
		else if (character < 0x800)
		{
			text += static_cast<char>(0xC0 | (character >> 6));
			text += static_cast<char>(0x80 | (character & 0x3F));
		}
		else
		{
			text += static_cast<char>(0xE0 | (character >> 12));
			text += static_cast<char>(0x80 | ((character >> 6) & 0x3F));
			text += static_cast<char>(0x80 | (character & 0x3F));
		}
	}

	// Windows-1252 differs from Latin-1 only here. 0: not used.
	constexpr std::array<uint16_t, 32> kWindows1252 = {
		0x20AC, 0, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0,
		0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178 };

	// U+00C0 to U+00FF without accents. '?': not a letter with an accent, kept as it is.
	constexpr std::string_view kPlainLetters = "aaaaaa?ceeeeiiii?nooooo?ouuuuy??aaaaaa?ceeeeiiii?nooooo?ouuuuy?y";

	// What the search compares names by: how well they match, then the order of the menu.
	auto Rank(const Item& item, std::string_view query)
	{
		const std::size_t at = query.empty() ? 0 : item.searchName.find(query);
		const int match = at == 0 ? 0 : at == std::string::npos ? 2 : 1;
		return std::make_tuple(match, item.order, item.cost, std::string_view(item.searchName));
	}
}

// 0x007F042C to 0x007F04B8. That only one can be built comes before the cheat there too.
Catalogue::Availability Catalogue::AvailabilityOf(const Conditions& conditions)
{
	if (conditions.forbidden) return Availability::Forbidden;
	if (conditions.alreadyBuilt) return Availability::AlreadyBuilt;
	if (conditions.needsToBeEarned && !conditions.earned && !conditions.everythingUnlocked) return Availability::NotYet;
	return conditions.ferries.value_or(0) >= kMostFerries ? Availability::LimitReached : Availability::Available;
}

// 0x007F0493 to 0x007F04B1.
bool Catalogue::IsSecret(const Conditions& conditions)
{
	return conditions.needsToBeEarned && conditions.secret && !conditions.alreadyBuilt && !conditions.everythingUnlocked;
}

std::span<const CategoryInfo> Catalogue::Categories() { return kCategories; }

std::string Catalogue::FillValues(std::string_view text, const std::function<std::optional<std::string>(uint32_t property, bool isMoney)>& valueOf)
{
	constexpr std::size_t kMark = 12;   // #m:ea54d286#
	std::string filled;
	for (std::size_t at = 0; at < text.size();)
	{
		const std::string_view mark = text.substr(at, kMark);
		const char kind = mark.size() == kMark && mark[0] == '#' && mark[2] == ':' && mark.back() == '#' ? mark[1] : ' ';
		const bool isMoney = kind == 'm' || kind == 'M';
		uint32_t property = 0;
		if (isMoney || kind == 'd' || kind == 'D')
		{
			const char* const end = mark.data() + kMark - 1;
			const auto [read, error] = std::from_chars(mark.data() + 3, end, property, 16);
			if (error == std::errc() && read == end)
				if (const auto value = valueOf(property, isMoney))
				{
					filled += *value;
					at += kMark;
					continue;
				}
		}
		filled += text[at++];
	}
	return filled;
}

std::string Catalogue::OneLine(std::string_view text)
{
	std::string line;
	for (const char letter : text)
	{
		if (letter != '\n' && letter != '\r') line += letter;
		else if (!line.empty() && line.back() != ' ') line += ' ';
	}
	return line;
}

std::string Catalogue::ToUtf8(std::string_view text)
{
	if (IsUtf8(text)) return std::string(text);
	std::string result;
	for (const char letter : text)
	{
		const unsigned char byte = static_cast<unsigned char>(letter);
		const uint32_t character = byte >= 0x80 && byte < 0xA0 ? kWindows1252[byte - 0x80u] : byte;
		if (character) AppendUtf8(result, character);
	}
	return result;
}

std::string Catalogue::Fold(std::string_view utf8)
{
	std::string result;
	for (std::size_t at = 0; at < utf8.size(); ++at)
	{
		const unsigned char byte = static_cast<unsigned char>(utf8[at]);
		if (byte >= 'A' && byte <= 'Z') { result += static_cast<char>(byte - 'A' + 'a'); continue; }
		// U+00C0 to U+00FF are 0xC3 and a byte from 0x80 to 0xBF.
		if (byte == 0xC3 && at + 1 < utf8.size())
		{
			const char plain = kPlainLetters[static_cast<unsigned char>(utf8[at + 1]) & 0x3Fu];
			if (plain != '?') { result += plain; ++at; continue; }
		}
		result += utf8[at];
	}
	return result;
}

void Catalogue::Prepare(Item& item) { item.searchName = Fold(item.name); }

namespace
{
	std::vector<std::string_view> WordsOf(std::string_view text)
	{
		std::vector<std::string_view> words;
		for (std::size_t at = 0; at < text.size();)
		{
			const std::size_t end = std::min(text.find(' ', at), text.size());
			if (end > at) words.push_back(text.substr(at, end - at));
			at = end + 1;
		}
		return words;
	}

	bool IsVisible(const Item& item, uint32_t menu)
	{
		if (item.availability == Availability::Forbidden) return false;
		return !item.isSecret || (item.shownInSubmenus && !IsOriginalMenu(menu));
	}

	// The menus that have something to show, with those around them.
	std::set<uint32_t> MenusInUse(const Content& content)
	{
		std::set<uint32_t> used;
		for (const Item& item : content.items)
			for (uint32_t menu : item.menus)
			{
				if (!IsVisible(item, menu)) continue;
				// Stops at a menu that was seen before, so also in a menu that is inside itself.
				while (used.insert(menu).second)
				{
					const Submenu* const submenu = content.submenus.Find(menu);
					if (!submenu) break;
					menu = submenu->parent;
				}
			}
		return used;
	}

	// In the category All: terrain and disasters have their own windows.
	bool IsInAny(const Item& item)
	{
		if (item.use == Use::Terrain || item.use == Use::Disaster) return false;
		return std::any_of(item.menus.begin(), item.menus.end(), [&](uint32_t menu) { return IsVisible(item, menu); });
	}

	// Whether the item is in one of `menus`, or inside of one when `deep`.
	bool IsIn(const Item& item, std::span<const uint32_t> menus, bool deep, const SubmenuTree& tree)
	{
		return std::any_of(item.menus.begin(), item.menus.end(), [&](uint32_t menu)
		{
			return IsVisible(item, menu) && std::any_of(menus.begin(), menus.end(),
				[&](uint32_t wanted) { return deep ? tree.IsInside(menu, wanted) : menu == wanted; });
		});
	}
}

const Catalogue::CategoryInfo& Catalogue::InfoOf(Category category) { return kCategories[static_cast<std::size_t>(category)]; }

City::Text Catalogue::TitleOf(Shelf shelf)
{
	switch (shelf)
	{
	case Shelf::Terrain: return City::Text::Terraform;
	case Shelf::Disasters: return City::Text::Disasters;
	default: return City::Text::Civic;
	}
}

Catalogue::Found Catalogue::Find(const Content& content, Category category, uint32_t submenu, std::string_view query)
{
	const std::string folded = Fold(query);
	const std::vector<std::string_view> words = WordsOf(folded);
	const bool all = category == Category::All;
	const std::span<const uint32_t> menus = submenu ? std::span<const uint32_t>(&submenu, 1) : InfoOf(category).menus;

	Found found;
	if (!all && words.empty())
	{
		const std::set<uint32_t> used = MenusInUse(content);
		found.submenus = content.submenus.In(menus);
		std::erase_if(found.submenus, [&](const Submenu* menu) { return !used.contains(menu->id); });
	}

	// The ranks are made once: sorting compares each item many times.
	const std::string_view first = words.empty() ? std::string_view() : words.front();
	using RankOfItem = decltype(Rank(std::declval<const Item&>(), first));
	std::vector<std::pair<RankOfItem, std::size_t>> ranked;
	for (std::size_t n = 0; n < content.items.size(); ++n)
	{
		const Item& item = content.items[n];
		if (all ? !IsInAny(item) : !IsIn(item, menus, !words.empty(), content.submenus)) continue;
		const auto has = [&](std::string_view word) { return item.searchName.find(word) != std::string::npos; };
		if (std::all_of(words.begin(), words.end(), has)) ranked.emplace_back(Rank(item, first), n);
	}
	std::sort(ranked.begin(), ranked.end());
	found.items.reserve(ranked.size());
	for (const auto& entry : ranked) found.items.push_back(entry.second);
	return found;
}
