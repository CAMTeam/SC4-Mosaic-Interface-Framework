#include "core/ThemeFile.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <set>

namespace
{
	using Theme::Palette;

	constexpr std::size_t kMostProblems = 20;
	constexpr std::size_t kLongestQuote = 40;

	struct Entry
	{
		std::string_view name;
		ImU32& (*colour)(Palette& palette);
	};

	constexpr Entry kEntries[] = {
		{ "panel", [](Palette& p) -> ImU32& { return p.panel; } },
		{ "status", [](Palette& p) -> ImU32& { return p.status; } },
		{ "header", [](Palette& p) -> ImU32& { return p.header; } },
		{ "card", [](Palette& p) -> ImU32& { return p.card; } },
		{ "folder", [](Palette& p) -> ImU32& { return p.folder; } },
		{ "edge", [](Palette& p) -> ImU32& { return p.edge; } },
		{ "line", [](Palette& p) -> ImU32& { return p.line; } },
		{ "strong", [](Palette& p) -> ImU32& { return p.strong; } },
		{ "text", [](Palette& p) -> ImU32& { return p.text; } },
		{ "quiet", [](Palette& p) -> ImU32& { return p.quiet; } },
		{ "accent", [](Palette& p) -> ImU32& { return p.accent; } },
		{ "hover", [](Palette& p) -> ImU32& { return p.hover; } },
		{ "open", [](Palette& p) -> ImU32& { return p.open; } },
		{ "icon", [](Palette& p) -> ImU32& { return p.icon; } },
		{ "good", [](Palette& p) -> ImU32& { return p.good; } },
		{ "bad", [](Palette& p) -> ImU32& { return p.bad; } },
		{ "score-low", [](Palette& p) -> ImU32& { return p.scores[0]; } },
		{ "score-middle", [](Palette& p) -> ImU32& { return p.scores[1]; } },
		{ "score-high", [](Palette& p) -> ImU32& { return p.scores[2]; } },
		{ "demand-r", [](Palette& p) -> ImU32& { return p.demands[0]; } },
		{ "demand-c", [](Palette& p) -> ImU32& { return p.demands[1]; } },
		{ "demand-i", [](Palette& p) -> ImU32& { return p.demands[2]; } },
		{ "age-children", [](Palette& p) -> ImU32& { return p.ages[0]; } },
		{ "age-teens", [](Palette& p) -> ImU32& { return p.ages[1]; } },
		{ "age-adults", [](Palette& p) -> ImU32& { return p.ages[2]; } },
		{ "age-seniors", [](Palette& p) -> ImU32& { return p.ages[3]; } },
	};

	struct Choice
	{
		std::string_view name, value;
		void (*use)(Theme::Layout& layout);
	};

	using Theme::Layout;
	using Theme::Side;
	constexpr Choice kChoices[] = {
		{ "status-bar", "bottom", [](Layout& l) { l.isStatusOnTop = false; } },
		{ "status-bar", "top", [](Layout& l) { l.isStatusOnTop = true; } },
		{ "toolbar", "bottom", [](Layout& l) { l.toolbar = { false, Side::Middle }; } },
		{ "toolbar", "bottom-left", [](Layout& l) { l.toolbar = { false, Side::Left }; } },
		{ "toolbar", "bottom-right", [](Layout& l) { l.toolbar = { false, Side::Right }; } },
		{ "toolbar", "top", [](Layout& l) { l.toolbar = { true, Side::Middle }; } },
		{ "toolbar", "top-left", [](Layout& l) { l.toolbar = { true, Side::Left }; } },
		{ "toolbar", "top-right", [](Layout& l) { l.toolbar = { true, Side::Right }; } },
		// Not at the bottom left: the game opens windows of its own there.
		{ "map", "bottom-right", [](Layout& l) { l.map = { false, Side::Right }; } },
		{ "map", "top-left", [](Layout& l) { l.map = { true, Side::Left }; } },
		{ "map", "top-right", [](Layout& l) { l.map = { true, Side::Right }; } },
		{ "population", "left", [](Layout& l) { l.population = Side::Left; } },
		{ "population", "right", [](Layout& l) { l.population = Side::Right; } },
	};

	// Nothing when no part of the layout has this name. Otherwise what is wrong with the value, or an empty text.
	std::optional<std::string> UseChoice(std::string_view name, const std::string& value, Layout& layout)
	{
		std::string possible;
		for (const Choice& choice : kChoices)
		{
			if (choice.name != name) continue;
			if (choice.value == value) { choice.use(layout); return std::string(); }
			possible += (possible.empty() ? "" : ", ") + std::string(choice.value);
		}
		if (possible.empty()) return {};
		return "not one of " + possible;
	}

	std::string_view Trim(std::string_view text)
	{
		constexpr std::string_view kSpace(" \t\0", 3);   // some editors end a text with a zero
		const std::size_t from = text.find_first_not_of(kSpace);
		return from == std::string_view::npos ? std::string_view() : text.substr(from, text.find_last_not_of(kSpace) - from + 1);
	}

	std::string Lower(std::string_view text)
	{
		std::string lower(text);
		for (char& letter : lower) letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
		return lower;
	}

	// #RRGGBB or #RRGGBBAA. Without the last two digits `old` says how solid the colour is.
	std::optional<ImU32> ColourOf(std::string_view text, ImU32 old)
	{
		if ((text.size() != 7 && text.size() != 9) || text[0] != '#') return {};
		int parts[4] = { 0, 0, 0, static_cast<int>(old >> IM_COL32_A_SHIFT & 0xFF) };
		for (std::size_t n = 0; n < text.size() / 2; ++n)
		{
			const auto digit = [&](std::size_t at) { return std::string_view("0123456789abcdef").find(static_cast<char>(std::tolower(static_cast<unsigned char>(text[at])))); };
			const std::size_t high = digit(n * 2 + 1), low = digit(n * 2 + 2);
			if (high == std::string_view::npos || low == std::string_view::npos) return {};
			parts[n] = static_cast<int>(high * 16 + low);
		}
		return IM_COL32(parts[0], parts[1], parts[2], parts[3]);
	}

	// Only the name of a file: a theme cannot make MOSAIC open anything outside the folder of the fonts.
	bool IsFontFile(std::string_view name)
	{
		const std::string lower = Lower(name);
		const bool hasType = lower.size() > 4 && (lower.ends_with(".ttf") || lower.ends_with(".otf") || lower.ends_with(".ttc"));
		return hasType && lower.size() < 100 && std::all_of(lower.begin(), lower.end(), [](unsigned char letter) {
			return (letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') || letter == ' ' || letter == '-' || letter == '_' || letter == '.'; });
	}

	ImU32 WithColourOf(ImU32 solidity, ImU32 colour) { return (solidity & IM_COL32_A_MASK) | (colour & ~IM_COL32_A_MASK); }
}

Theme::File Theme::Parse(std::string_view text)
{
	File file;
	std::set<std::string_view> found;
	if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);   // some editors begin a file with this mark
	Palette standard;
	for (std::size_t number = 1; !text.empty(); ++number)
	{
		const std::size_t end = std::min(text.find_first_of("\r\n"), text.size());
		const std::string_view line = Trim(text.substr(0, end));
		text.remove_prefix(std::min(end + (text.substr(end).starts_with("\r\n") ? 2 : 1), text.size()));
		if (line.empty() || line[0] == ';') continue;
		const auto report = [&](const std::string& what) {
			if (file.problems.size() < kMostProblems) file.problems.push_back("line " + std::to_string(number) + ": " + what + ": " + std::string(line.substr(0, kLongestQuote))); };
		const std::size_t equal = line.find('=');
		if (equal == std::string_view::npos) { report("no ="); continue; }
		const std::string name = Lower(Trim(line.substr(0, equal)));
		const std::string_view value = Trim(line.substr(equal + 1));
		if (name == "name") { file.name = value; continue; }
		if (name == "font")
		{
			if (IsFontFile(value)) file.font = value;
			else report("not the name of a font file");
			continue;
		}
		if (const auto mistake = UseChoice(name, Lower(value), file.layout))
		{
			if (!mistake->empty()) report(*mistake);
			continue;
		}
		const Entry* const entry = std::find_if(std::begin(kEntries), std::end(kEntries), [&](const Entry& one) { return one.name == name; });
		if (entry == std::end(kEntries)) { report("unknown name"); continue; }
		ImU32& colour = entry->colour(file.palette);
		const std::optional<ImU32> wanted = ColourOf(value, entry->colour(standard));
		if (!wanted) { report("not a colour such as #RRGGBB"); continue; }
		colour = *wanted;
		found.insert(entry->name);
	}
	// They are the accent, only less solid.
	if (found.contains("accent"))
	{
		if (!found.contains("open")) file.palette.open = WithColourOf(file.palette.open, file.palette.accent);
		if (!found.contains("folder")) file.palette.folder = WithColourOf(file.palette.folder, file.palette.accent);
	}
	return file;
}

std::vector<std::string_view> Theme::ColourNames()
{
	std::vector<std::string_view> names;
	for (const Entry& entry : kEntries) names.push_back(entry.name);
	return names;
}

std::vector<std::string_view> Theme::LayoutNames()
{
	std::vector<std::string_view> names;
	for (const Choice& choice : kChoices) if (names.empty() || names.back() != choice.name) names.push_back(choice.name);
	return names;
}
