#include "statistics/StatisticsModel.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <tuple>

namespace
{
	using namespace Statistics;

	// Graphs of Maxis by theme: people, mayor and money, traffic, services, pollution.
	constexpr uint32_t kMaxisGraphs[] = { 0x11, 0x0E, 0x13, 0x05, 0x0D, 0x12, 0x01, 0x02, 0x03, 0x04, 0x0B, 0x18, 0x0C, 0x06, 0x07, 0x0A, 0x08, 0x09 };
	constexpr uint32_t kRowsOfPage = 6;    // of buttons, in the window of SC4SIM

	constexpr Period kPeriods[] = { { 12, 30, 0x2A5D4165 }, { 60, 30, 0xCA5D417F }, { 120, 30, 0xCA5D4184 },
		{ 100, 182, 0x8A5D4189 }, { 100, 365, 0x8A5D418E }, { 100, 1825, 0x2A5D4194 } };

	// 1, 2 or 5 with zeros, and not smaller than `least`.
	float RoundStep(float least)
	{
		const float power = std::pow(10.0f, std::floor(std::log10(least)));
		for (const float factor : { 1.0f, 2.0f, 5.0f }) if (factor * power >= least * 0.999f) return factor * power;
		return 10.0f * power;
	}

	// The mean of the value and its logarithm, so that small values are seen beside large ones (0x0076BFA9).
	float Squeeze(float value, float limit)
	{
		return value < 1.0f || limit <= 1.0f ? 0.0f : std::min((std::log(value) / std::log(limit) + value / limit) * 0.5f, 1.0f);
	}
}

std::vector<uint32_t> Statistics::OrderOf(const std::vector<Place>& places)
{
	using Rank = std::tuple<int, uint32_t, uint32_t, uint32_t, uint32_t>;
	std::vector<std::pair<Rank, uint32_t>> ranked;
	for (const Place& place : places)
	{
		if (place.isHidden) continue;
		const auto* const maxis = std::find(std::begin(kMaxisGraphs), std::end(kMaxisGraphs), place.id);
		if (place.cell) ranked.push_back({ { 0, place.cell->second / kRowsOfPage, place.cell->first, place.cell->second, place.id }, place.id });
		else if (maxis != std::end(kMaxisGraphs)) ranked.push_back({ { 1, 0, 0, static_cast<uint32_t>(maxis - std::begin(kMaxisGraphs)), 0 }, place.id });
	}
	std::sort(ranked.begin(), ranked.end());
	std::vector<uint32_t> order;
	for (const auto& entry : ranked) order.push_back(entry.second);
	return order;
}

std::span<const Period> Statistics::Periods() { return kPeriods; }

std::optional<float> Statistics::Combined(const Plot& plot, std::optional<float> first, std::optional<float> second)
{
	if (!first) return std::nullopt;
	const float other = second.value_or(0.0f);
	float value = *first;
	switch (plot.combine)
	{
	case Combine::Add: value += other; break;
	case Combine::Subtract: value -= other; break;
	case Combine::Multiply: value *= other; break;
	case Combine::Divide: value = std::fabs(other) > 1e-6f ? value / other : 0.0f; break;
	case Combine::First:
	case Combine::Squeeze: break;
	}
	value *= plot.scale;
	return std::isfinite(value) ? std::optional(value) : std::nullopt;
}

Axis Statistics::AxisOf(const Graph& graph, const Values& values, const std::vector<bool>& isShown)
{
	float lowest = 0.0f, highest = 0.0f;
	for (std::size_t n = 0; n < values.plots.size(); ++n)
	{
		if (n < isShown.size() && !isShown[n]) continue;
		for (const std::optional<float>& value : values.plots[n])
		{
			if (!value) continue;
			lowest = std::min(lowest, *value);
			highest = std::max(highest, *value);
		}
	}
	lowest = graph.lowest.value_or(lowest);
	highest = graph.highest.value_or(highest);
	if (!(highest > lowest)) highest = lowest + 1.0f;
	constexpr float kLines = 5.0f, kMostLines = 12.0f;
	Axis axis{ lowest, highest, RoundStep((highest - lowest) / kLines) };
	if (graph.step && *graph.step > 0.0f && (highest - lowest) / *graph.step <= kMostLines) axis.step = *graph.step;
	if (!graph.lowest) axis.lowest = std::floor(lowest / axis.step) * axis.step;
	if (!graph.highest) axis.highest = std::ceil(highest / axis.step) * axis.step;
	return axis;
}

float Statistics::LengthOf(const Plot& plot, const Axis& axis, float value)
{
	if (plot.combine == Combine::Squeeze && plot.scale != 0.0f)
	{
		const float plain = value / plot.scale;   // the game applies the factor after this
		value = plot.scale * (plain < 0.0f ? axis.lowest * Squeeze(-plain, -axis.lowest) : axis.highest * Squeeze(plain, axis.highest));
	}
	return std::clamp((value - axis.lowest) / (axis.highest - axis.lowest), 0.0f, 1.0f);
}

uint32_t Statistics::EasyToSee(uint32_t colour, bool onLight)
{
	constexpr float kLeast = 110.0f;             // brightness of a line that is easy to see on a dark window
	constexpr float kDark = 60.0f, kMost = 130.0f;   // on a light one: up to kDark as it is, and white would be kMost
	const float red = static_cast<float>(colour >> 16 & 0xFF), green = static_cast<float>(colour >> 8 & 0xFF), blue = static_cast<float>(colour & 0xFF);
	const float brightness = red * 0.299f + green * 0.587f + blue * 0.114f;
	if (onLight ? brightness <= kDark : brightness >= kLeast) return colour;
	// Mixed with so much white or black. On a light window lighter colours stay lighter than others: two greens do not become one.
	const float other = onLight ? 0.0f : 255.0f;
	const float wanted = kDark + (brightness - kDark) * (kMost - kDark) / (255.0f - kDark);
	const float share = onLight ? 1.0f - wanted / brightness : (kLeast - brightness) / (255.0f - brightness);
	const auto mixed = [&](float part) { return static_cast<uint32_t>(std::lround(part + (other - part) * share)); };
	return mixed(red) << 16 | mixed(green) << 8 | mixed(blue);
}

std::string Statistics::Format(float value, float step, Population::NumberStyle style)
{
	const int decimals = step >= 1.0f ? 0 : step >= 0.1f ? 1 : 2;
	const int64_t parts = decimals == 0 ? 1 : decimals == 1 ? 10 : 100;
	const int64_t whole = std::llround(static_cast<double>(value) * static_cast<double>(parts));
	std::string text = Population::FormatNumber(whole / parts, style);
	if (whole < 0 && whole / parts == 0) text.insert(0, "-");
	if (decimals == 0) return text;
	char digits[8]{};
	std::snprintf(digits, sizeof(digits), "%0*lld", decimals, static_cast<long long>(std::llabs(whole % parts)));
	return text + style.decimal + digits;
}

std::string Statistics::AdviceOf(const std::string& text)
{
	const std::size_t bar = text.find('|');
	const std::size_t from = bar == std::string::npos ? 0 : text.find_first_not_of(' ', bar + 1);
	return from == std::string::npos ? std::string() : text.substr(from);
}

std::optional<float> Statistics::ScoreOf(std::span<const float> curve, std::optional<float> value)
{
	const std::size_t points = curve.size() / 2;
	if (!value || points == 0 || !std::isfinite(*value)) return std::nullopt;
	const auto x = [&](std::size_t n) { return curve[n * 2]; };
	const auto y = [&](std::size_t n) { return curve[n * 2 + 1]; };
	float score = y(points - 1);
	if (*value <= x(0)) score = y(0);
	else
		for (std::size_t n = 1; n < points; ++n)
		{
			if (*value >= x(n)) continue;
			score = y(n - 1) + (y(n) - y(n - 1)) * (*value - x(n - 1)) / (x(n) - x(n - 1));
			break;
		}
	return std::clamp(score, 0.0f, 1.0f);
}
