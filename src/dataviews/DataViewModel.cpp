#include "dataviews/DataViewModel.h"

#include <algorithm>
#include <iterator>
#include <string_view>

namespace
{
	// By theme: services, utilities, city, pollution; traffic; desirability.
	constexpr uint32_t kOrder[] = {
		0x05, 0x03, 0x1B, 0x1C,                             // fire, police, education, health
		0x07, 0x0A,                                         // power, water
		0x1E, 0x02, 0x01, 0x20,                             // zones, land value, mayor rating, age
		0x08, 0x18, 0x19, 0x1A,                             // pollution: air, water, garbage, radiation
		0x09, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55,
		0x14, 0x28, 0x29, 0x2A, 0x15, 0x34, 0x35, 0x36, 0x16, 0x32, 0x33, 0x17, 0x3C, 0x3D, 0x3E, 0x3F };
	constexpr uint32_t kCongestion = 0x09, kFirstVolume = 0x4C, kLastVolume = 0x55;
	constexpr uint32_t kFirstZones = 0x14, kLastZones = 0x17, kFirstDemand = 0x28, kLastDemand = 0x3F;

	bool IsBlank(const std::string& text) { return text.find_first_not_of(" \t\r\n") == std::string::npos; }
}

DataViews::Group DataViews::GroupOf(uint32_t mode)
{
	if (mode == kCongestion || (mode >= kFirstVolume && mode <= kLastVolume)) return Group::Traffic;
	if ((mode >= kFirstZones && mode <= kLastZones) || (mode >= kFirstDemand && mode <= kLastDemand)) return Group::Desirability;
	return Group::General;
}

void DataViews::Sort(std::vector<DataView>& views)
{
	const auto rank = [](const DataView& view) { return std::find(std::begin(kOrder), std::end(kOrder), view.mode) - std::begin(kOrder); };
	std::stable_sort(views.begin(), views.end(), [&](const DataView& a, const DataView& b) { return rank(a) != rank(b) ? rank(a) < rank(b) : a.mode < b.mode; });
}

std::vector<DataViews::LegendRow> DataViews::LegendOf(const std::vector<uint32_t>& colours, const std::vector<std::string>& texts)
{
	std::vector<LegendRow> rows;
	for (std::size_t n = 0; n < colours.size(); ++n)
	{
		const bool hasText = n < texts.size() && !IsBlank(texts[n]);
		if (colours[n] == 0 && !hasText) continue;
		rows.push_back({ colours[n] & 0xFFFFFF, hasText ? texts[n] : std::string() });
	}
	return rows;
}

std::string DataViews::NameOf(const std::string& exemplarName)
{
	constexpr std::string_view kPrefix = "DataView: ";
	return exemplarName.size() > kPrefix.size() && exemplarName.starts_with(kPrefix) ? exemplarName.substr(kPrefix.size()) : exemplarName;
}
