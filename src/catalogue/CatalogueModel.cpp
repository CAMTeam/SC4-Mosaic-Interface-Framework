// Occupant groups: SimCity_1.dat (the groups of its buildings) and the tables of the original menus in SimCity 4.exe
// 1.1.641, 0x00ABC010 to 0x00ABC058: parks 0x1006, rails 0x1300, police 0x1500 and 0x1501, and so on. One difference: the
// original shows a power plant that burns waste only with the waste buildings (0x007F3ADE), here it is also with the power
// plants.

#include "catalogue/CatalogueModel.h"

#include <algorithm>
#include <array>
#include <tuple>
#include <utility>

namespace
{
	using namespace Catalogue;
	using City::Text;

	constexpr uint32_t kPower[] = { 0x1400 };
	constexpr uint32_t kWater[] = { 0x1401 };
	constexpr uint32_t kWaste[] = { 0x1402 };
	constexpr uint32_t kPolice[] = { 0x1500, 0x1501 };
	constexpr uint32_t kFire[] = { 0x1502 };
	constexpr uint32_t kEducation[] = { 0x1503, 0x1504, 0x1505, 0x1506 };
	constexpr uint32_t kHealth[] = { 0x1507 };
	constexpr uint32_t kTransit[] = { 0x1300, 0x130A };
	constexpr uint32_t kAirports[] = { 0x1508 };
	constexpr uint32_t kSeaports[] = { 0x1519 };
	constexpr uint32_t kParks[] = { 0x1006 };
	constexpr uint32_t kLandmarks[] = { 0x150A };
	constexpr uint32_t kRewards[] = { 0x150B };

	constexpr CategoryInfo kCategories[] = {
		{ Category::All, Text::AllBuildings, "civic", {} },
		{ Category::Power, Text::PowerPlants, "utilities", kPower },
		{ Category::Water, Text::WaterBuildings, "water", kWater },
		{ Category::Waste, Text::WasteBuildings, "waste", kWaste },
		{ Category::Police, Text::Police, "police", kPolice },
		{ Category::Fire, Text::Fire, "fire", kFire },
		{ Category::Education, Text::Education, "education", kEducation },
		{ Category::Health, Text::Health, "health", kHealth },
		{ Category::Transit, Text::Stations, "transit", kTransit },
		{ Category::Airports, Text::Airports, "airport", kAirports },
		{ Category::Seaports, Text::Seaports, "seaport", kSeaports },
		{ Category::Parks, Text::Parks, "landscape", kParks },
		{ Category::Landmarks, Text::Landmarks, "landmark", kLandmarks },
		{ Category::Rewards, Text::Rewards, "reward", kRewards },
	};

	constexpr uint32_t Bit(Category category) { return 1u << static_cast<uint32_t>(category); }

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
	auto Rank(const Building& building, std::string_view query)
	{
		const std::size_t at = query.empty() ? 0 : building.searchName.find(query);
		const int match = at == 0 ? 0 : at == std::string::npos ? 2 : 1;
		return std::make_tuple(match, building.order, building.cost, std::string_view(building.searchName));
	}
}

// 0x007F042C to 0x007F04B8. That only one can be built comes before the cheat there too.
Catalogue::Availability Catalogue::AvailabilityOf(const Conditions& conditions)
{
	if (conditions.forbidden) return Availability::Hidden;
	if (conditions.alreadyBuilt) return Availability::AlreadyBuilt;
	if (!conditions.needsToBeEarned || conditions.everythingUnlocked) return Availability::Available;
	if (conditions.secret) return Availability::Hidden;
	return conditions.earned ? Availability::Available : Availability::NotYet;
}

std::span<const CategoryInfo> Catalogue::Categories() { return kCategories; }

uint32_t Catalogue::CategoryBits(std::span<const uint32_t> occupantGroups)
{
	uint32_t bits = 0;
	for (const CategoryInfo& category : kCategories)
		for (const uint32_t group : category.occupantGroups)
			if (std::find(occupantGroups.begin(), occupantGroups.end(), group) != occupantGroups.end()) bits |= Bit(category.category);
	return bits ? bits | Bit(Category::All) : 0;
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

void Catalogue::Prepare(Building& building) { building.searchName = Fold(building.name); }

std::vector<std::size_t> Catalogue::Find(std::span<const Building> buildings, Category category, std::string_view query)
{
	const std::string folded = Fold(query);
	std::vector<std::string_view> words;
	for (std::size_t at = 0; at < folded.size();)
	{
		const std::size_t end = std::min(folded.find(' ', at), folded.size());
		if (end > at) words.push_back(std::string_view(folded).substr(at, end - at));
		at = end + 1;
	}

	// The ranks are made once: sorting compares each building many times.
	const std::string_view first = words.empty() ? std::string_view() : words.front();
	std::vector<std::pair<decltype(Rank(buildings[0], first)), std::size_t>> ranked;
	for (std::size_t n = 0; n < buildings.size(); ++n)
	{
		const Building& building = buildings[n];
		if (building.availability == Availability::Hidden || !(building.categories & Bit(category))) continue;
		const auto has = [&](std::string_view word) { return building.searchName.find(word) != std::string::npos; };
		if (std::all_of(words.begin(), words.end(), has)) ranked.emplace_back(Rank(building, first), n);
	}
	std::sort(ranked.begin(), ranked.end());
	std::vector<std::size_t> found;
	found.reserve(ranked.size());
	for (const auto& entry : ranked) found.push_back(entry.second);
	return found;
}
