#include "themes/ThemeList.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>

namespace
{
	constexpr std::string_view kStandardName = "MOSAIC";

	std::string Lower(std::string text)
	{
		for (char& letter : text) letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
		return text;
	}
}

std::vector<Themes::Entry> Themes::Arrange(std::vector<Entry> found)
{
	std::erase_if(found, [](const Entry& entry) { return entry.id == kStandard; });
	for (Entry& entry : found) if (entry.file.name.empty()) entry.file.name = Written(entry.id);
	std::sort(found.begin(), found.end(), [](const Entry& a, const Entry& b) {
		const std::string first = Lower(a.file.name), second = Lower(b.file.name);
		return first != second ? first < second : a.id < b.id; });
	found.erase(std::unique(found.begin(), found.end(), [](const Entry& a, const Entry& b) { return a.id == b.id; }), found.end());
	Entry standard;
	standard.file.name = kStandardName;
	found.insert(found.begin(), std::move(standard));
	return found;
}

const Themes::Entry& Themes::Find(const std::vector<Entry>& themes, uint32_t id)
{
	const auto found = std::find_if(themes.begin(), themes.end(), [id](const Entry& entry) { return entry.id == id; });
	return found != themes.end() ? *found : themes.front();
}

std::string Themes::Written(uint32_t id)
{
	if (id == kStandard) return std::string(kStandardName);
	char text[16]{};
	std::snprintf(text, sizeof(text), "0x%08X", static_cast<unsigned>(id));
	return text;
}

uint32_t Themes::Parse(std::string_view written)
{
	if (!written.starts_with("0x") && !written.starts_with("0X")) return kStandard;
	written.remove_prefix(2);
	uint32_t id = kStandard;
	const auto [end, error] = std::from_chars(written.data(), written.data() + written.size(), id, 16);
	return error == std::errc() && end == written.data() + written.size() ? id : kStandard;
}
