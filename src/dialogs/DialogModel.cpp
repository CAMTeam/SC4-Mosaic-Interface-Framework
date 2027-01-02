#include "dialogs/DialogModel.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <utility>

Dialogs::Tone Dialogs::ToneOf(uint32_t colour)
{
	const int red = colour >> 16 & 0xFF, green = colour >> 8 & 0xFF, blue = colour & 0xFF;
	const int highest = std::max({ red, green, blue }), lowest = std::min({ red, green, blue });
	constexpr int kStrong = 80;    // the blue of the normal texts, (63, 73, 103) and (0, 16, 84), is not a strong colour
	if (highest - lowest < kStrong || (blue == highest && highest < 128)) return Tone::Plain;
	if (red == highest && green < (red + blue) / 2 + kStrong / 2) return Tone::Bad;
	if (green == highest) return Tone::Good;
	return Tone::Other;
}

bool Dialogs::IsBlank(const std::string& text) { return text.find_first_not_of(" \t\r\n") == std::string::npos; }

namespace
{
	std::string Trimmed(std::string_view text)
	{
		const std::size_t from = text.find_first_not_of(" \t\r\n");
		if (from == std::string_view::npos) return {};
		std::string lower(text.substr(from, text.find_last_not_of(" \t\r\n") - from + 1));
		for (char& letter : lower) letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
		return lower;
	}

	// RRGGBB. A # before it is allowed, but the game can take two of them in one caption for a value to fill in.
	std::optional<uint32_t> ColourFrom(std::string_view text)
	{
		if (text.starts_with('#')) text.remove_prefix(1);
		uint32_t colour = 0;
		const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), colour, 16);
		if (text.size() != 6 || error != std::errc() || end != text.data() + text.size()) return {};
		return colour;
	}
}

std::optional<Dialogs::Look> Dialogs::ParseLook(std::string_view caption)
{
	constexpr std::string_view kMark = "mosaic:";
	const std::string text = Trimmed(caption);
	if (!text.starts_with(kMark)) return {};
	Look look;
	bool isEmpty = true;
	std::string_view rest = std::string_view(text).substr(kMark.size());
	while (!rest.empty())
	{
		const std::size_t end = std::min(rest.find(';'), rest.size());
		const std::string part = Trimmed(rest.substr(0, end));
		rest.remove_prefix(std::min(end + 1, rest.size()));
		if (part.empty()) continue;
		isEmpty = false;
		const std::size_t equal = std::min(part.find('='), part.size());
		const std::string name = Trimmed(std::string_view(part).substr(0, equal));
		const std::string value = Trimmed(std::string_view(part).substr(std::min(equal + 1, part.size())));
		const std::optional<uint32_t> colour = name == "header" ? ColourFrom(value) : std::nullopt;
		if (colour) look.header = colour;
		else if (name == "background" && value == "own") look.hasOwnBackground = true;
		else if (name == "window" && value == "original") look.isOriginal = true;
		else if (look.problem.empty()) look.problem = part;
	}
	if (isEmpty) look.problem = kMark;
	return look;
}

std::string Dialogs::HintOf(const std::string& tip)
{
	const std::size_t bar = tip.find('|');
	if (bar == std::string::npos) return tip;
	std::size_t text = bar + 1;
	while (text < tip.size() && tip[text] == ' ') ++text;
	if (bar == 0) return tip.substr(text);
	return text == tip.size() ? tip.substr(0, bar) : tip.substr(0, bar) + "\n" + tip.substr(text);
}

Dialogs::Area Dialogs::Common(const Area& area, const Area& frame)
{
	return { std::max(area.left, frame.left), std::max(area.top, frame.top), std::min(area.right, frame.right), std::min(area.bottom, frame.bottom) };
}

bool Dialogs::IsPaper(const std::vector<uint32_t>& pixels)
{
	constexpr int kLight = 170, kGrey = 60;   // lowest brightness, and the largest difference between red, green and blue
	std::size_t seen = 0, paper = 0;
	for (const uint32_t pixel : pixels)
	{
		if (pixel >> 24 < 128) continue;
		++seen;
		const int red = pixel & 0xFF, green = pixel >> 8 & 0xFF, blue = pixel >> 16 & 0xFF;
		const int highest = std::max({ red, green, blue }), lowest = std::min({ red, green, blue });
		if (lowest >= kLight && highest - lowest <= kGrey) ++paper;
	}
	return seen > 0 && paper * 2 > seen;
}

bool Dialogs::FillPaper(std::vector<uint32_t>& pixels)
{
	constexpr uint32_t kPaper = 0xFFE3E8DE;   // the fill colour of the pages in the UI scripts
	constexpr uint32_t kDark = 110;           // the highest of red, green and blue
	constexpr std::size_t kDarkPart = 5;      // one of so many: the edges of smooth letters are light
	constexpr uint32_t kWhite = 240;          // the lowest of them
	constexpr std::size_t kWhitePart = 20;    // white text with a dark shadow has more
	constexpr uint32_t kTint = 60;
	std::size_t seen = 0, dark = 0, white = 0, coloured = 0;
	for (const uint32_t pixel : pixels)
	{
		if (pixel >> 24 < 128) continue;
		++seen;
		const auto [lowest, highest] = std::minmax({ pixel & 0xFF, pixel >> 8 & 0xFF, pixel >> 16 & 0xFF });
		if (highest < kDark) ++dark;
		if (lowest >= kWhite) ++white;
		if (highest - lowest > kTint) ++coloured;
	}
	if (seen == 0 || seen * 3 > pixels.size() || dark * kDarkPart < seen || white * kWhitePart > seen || coloured * 2 > seen) return false;
	for (uint32_t& pixel : pixels) if (pixel >> 24 < 128) pixel = kPaper;
	return true;
}

void Dialogs::Recolour(std::vector<uint32_t>& pixels, uint32_t ground, uint32_t ink)
{
	constexpr float kPaper = 222.0f;   // brightness of the paper of the original
	constexpr float kTint = 60.0f;
	const auto partOf = [](uint32_t colour, int shift) { return static_cast<float>(colour >> shift & 0xFF); };
	const bool isLighter = partOf(ink, 8) > partOf(ground, 8);
	for (uint32_t& pixel : pixels)
	{
		if (pixel >> 24 == 0) continue;
		const float highest = std::max({ partOf(pixel, 0), partOf(pixel, 8), partOf(pixel, 16) }), lowest = std::min({ partOf(pixel, 0), partOf(pixel, 8), partOf(pixel, 16) });
		const float middle = (highest + lowest) * 0.5f, paper = std::min(middle / kPaper, 1.0f);
		// The tint of the paper goes. Colours with a meaning, such as links, stay and become a little lighter on a dark ground.
		const bool isColour = highest - lowest > kTint;
		const float lift = isColour && isLighter ? 40.0f : 0.0f;
		const float distance = isColour ? 1.0f : 0.25f;   // from grey
		uint32_t moved = pixel & 0xFF000000u;
		for (const int shift : { 0, 8, 16 })
		{
			const float wanted = partOf(ink, shift) + (partOf(ground, shift) - partOf(ink, shift)) * paper + lift;
			moved |= static_cast<uint32_t>(std::lround(std::clamp(wanted + (partOf(pixel, shift) - middle) * distance, 0.0f, 255.0f))) << shift;
		}
		pixel = moved;
	}
}

bool Dialogs::IsArtOnPaper(const std::vector<uint32_t>& pixels, uint32_t width)
{
	constexpr int kPaper[] = { 222, 232, 227 };   // red, green and blue of the fill of the query windows in SimCity_1.dat
	constexpr int kNear = 12;                     // plugins are not exact, and images of 16 bits round the colours
	constexpr int kStrong = 60;                   // the difference between red, green and blue in a colour that Recolour would spoil
	constexpr std::size_t kLowest = 40;           // the symbols and rating strips of the game are up to 22 high
	const std::size_t height = width ? pixels.size() / width : 0;
	if (height < kLowest) return false;
	std::size_t edge = 0, paper = 0, coloured = 0;
	for (std::size_t i = 0; i < height * width; ++i)
	{
		const std::size_t x = i % width, y = i / width;
		const int parts[] = { static_cast<int>(pixels[i] & 0xFF), static_cast<int>(pixels[i] >> 8 & 0xFF), static_cast<int>(pixels[i] >> 16 & 0xFF) };
		const bool isSeen = pixels[i] >> 24 >= 128;
		if (isSeen && std::max({ parts[0], parts[1], parts[2] }) - std::min({ parts[0], parts[1], parts[2] }) > kStrong) ++coloured;
		if (x != 0 && y != 0 && x != width - 1 && y != height - 1) continue;
		++edge;
		if (isSeen && std::abs(parts[0] - kPaper[0]) <= kNear && std::abs(parts[1] - kPaper[1]) <= kNear && std::abs(parts[2] - kPaper[2]) <= kNear) ++paper;
	}
	return paper * 4 >= edge * 3 && coloured * 10 <= height * width;
}

bool Dialogs::HasOneColour(const std::vector<uint32_t>& pixels)
{
	return std::all_of(pixels.begin(), pixels.end(), [&](uint32_t pixel) { return pixel == pixels.front(); });
}

void Dialogs::DisableWithoutMouse(Control& control)
{
	if (control.takesMouse) return;
	switch (control.kind)
	{
	case Kind::Button:
		// Plugins use these for texts, which keep their colour.
		if (!control.isLabel) control.isEnabled = false;
		break;
	case Kind::Edit: case Kind::Check: case Kind::Slider:
		control.isEnabled = false;
		break;
	default:
		break;
	}
}

bool Dialogs::TakesMouse(const Dialog& dialog)
{
	return std::any_of(dialog.controls.begin(), dialog.controls.end(), [](const Control& control) {
		switch (control.kind)
		{
		case Kind::Text:
		case Kind::Fill:
		case Kind::Picture: return false;
		case Kind::Canvas: return control.takesMouse;
		default: return control.takesMouse;
		} });
}

bool Dialogs::UpdateStack(std::vector<uint64_t>& stack, const std::vector<Placed>& windows)
{
	std::vector<uint64_t> wanted;
	for (const Placed& window : windows) wanted.push_back(window.id);
	std::erase_if(stack, [&](uint64_t id) { return std::find(wanted.begin(), wanted.end(), id) == wanted.end(); });
	std::vector<uint64_t> next;
	for (const uint64_t id : wanted) if (std::find(stack.begin(), stack.end(), id) == stack.end()) next.push_back(id);
	next.insert(next.end(), stack.begin(), stack.end());

	// MOSAIC draws them larger than the original.
	const auto grown = [](const Area& area) {
		const int32_t x = area.Width() / 2, y = area.Height() / 2;
		return Area{ area.left - x, area.top - y, area.right + x, area.bottom + y }; };
	const auto levelOf = [&](uint64_t id) { return std::find(next.begin(), next.end(), id); };
	bool isRight = true;
	for (std::size_t front = 1; front < windows.size(); ++front)
		for (std::size_t back = 0; back < front; ++back)
		{
			const Area common = Common(grown(windows[back].place), grown(windows[front].place));
			if (common.Width() > 0 && common.Height() > 0 && levelOf(windows[back].id) > levelOf(windows[front].id)) isRight = false;
		}
	stack = isRight ? next : wanted;
	return isRight;
}

std::string_view Dialogs::IconOf(uint32_t button, uint32_t window)
{
	constexpr uint32_t kSmallLegend = 0x6BB92BCA, kOpenLegend = 0x4BB92C1F;   // in the driving windows the same button closes
	if (window == kSmallLegend && button == kOpenLegend) return "expand";
	constexpr std::pair<uint32_t, std::string_view> kIcons[] = {
		// Beside the title of a window.
		{ 0x2BF3269B, "close" }, { 0x4A231510, "close" }, { 0x4BB92C1F, "close" }, { 0x2A1F1F24, "close" }, { 0xAA1F1E85, "close" },
		{ 0x0A8B7E01, "expand" }, { 0x4A32CA92, "expand" }, { 0x4BB92C20, "expand" }, { 0x8A1F1E93, "expand" }, { 0xAA3AC40E, "expand" },
		{ 0xCA19DD28, "expand" }, { 0xCBC61567, "expand" },
		{ 0x0A32CAC3, "collapse" }, { 0x4BB92C21, "collapse" }, { 0xA32CACD4, "collapse" }, { 0xAA1D9734, "collapse" }, { 0xAA3AC40F, "collapse" },
		{ 0xEBC619FD, "collapse" },
		{ 0xEBB91356, "collapse" },   // the legend of the trips (0xABB0120F)
		{ 0x2A1D973E, "back" }, { 0x8A15EFE6, "back" }, { 0xAA1F1E96, "back" },
		{ 0x2A1F1F40, "refresh" }, { 0x6A1D96C3, "refresh" }, { 0xAA1D969D, "refresh" }, { 0xEA1F1EAC, "refresh" },
		// News and advisors (0x2A2AED99, 0x4A160034 and 0xCBC905CD).
		{ 0xCA2AEDCC, "news" },
		{ 0xCA15C7CF, "zones" }, { 0x2A15C7F1, "budget" }, { 0x6A15C7AA, "utilities" }, { 0x8A15C802, "police" }, { 0x6A15C7BE, "health" },
		{ 0xAA15C7E2, "transit" }, { 0xAA15C795, "landscape" },
		{ 0x0A15EFBC, kFrameIcon }, { 0x6A1D97D5, kFrameIcon },   // around a face
		// My Sims (0xAA1F1F57).
		{ 0xABB27A7A, "udriveit" }, { 0xEBF9E342, "microphone" }, { 0x4BBA8AA1, "transit" },
		{ 0x8A8F410C, "addsim" }, { 0x8A8F410D, "addsim" }, { 0x8A8F410E, "addsim" }, { 0x8A8F410F, "addsim" }, { 0x8A8F4120, "addsim" },
		{ 0x8A1F1DC3, kFrameIcon }, { 0x8A1F1DCC, kFrameIcon }, { 0xAA1F1DD6, kFrameIcon }, { 0x6A1F1DE0, kFrameIcon }, { 0x4A1F1DEA, kFrameIcon },
		{ 0xCA1F1E9B, kFrameIcon },
		{ 0xEA628ABC, "profile" }, { 0x0AA1F2EA, "profile" }, { 0x0AA1F2EB, "profile" }, { 0xEA628ABD, "news" }, { 0xEA628ABE, "news" },
		{ 0xAA1F1EA3, "evict" }, { 0x8A1F1DD3, "goto" }, { 0xEA1F1DBA, "mysims" },
		{ 0x4BBAAA50, "goto" }, { 0x6BBAAA5D, "udriveit" }, { 0x2BBAAA79, "home" }, { 0x8BBAAA80, "job" },
	};
	const auto found = std::find_if(std::begin(kIcons), std::end(kIcons), [&](const auto& icon) { return icon.first == button; });
	return found == std::end(kIcons) ? std::string_view() : found->second;
}

void Dialogs::Trim(Dialog& dialog, const Area& background)
{
	const Area whole{ 0, 0, dialog.place.Width(), dialog.place.Height() };
	Area used = Common(background, whole);
	bool isEmpty = used.Width() <= 0 || used.Height() <= 0;
	for (const Control& control : dialog.controls)
	{
		const Area seen = Common(control.area, whole);
		if (control.isOnlyIfPainted || seen.Width() <= 0 || seen.Height() <= 0) continue;
		used = isEmpty ? seen : Area{ std::min(used.left, seen.left), std::min(used.top, seen.top), std::max(used.right, seen.right), std::max(used.bottom, seen.bottom) };
		isEmpty = false;
	}
	if (isEmpty) return;
	for (Control& control : dialog.controls)
		control.area = { control.area.left - used.left, control.area.top - used.top, control.area.right - used.left, control.area.bottom - used.top };
	const int32_t left = dialog.place.left, top = dialog.place.top;
	dialog.place = { left + used.left, top + used.top, left + used.right, top + used.bottom };
}

void Dialogs::AlignNames(Dialog& dialog)
{
	constexpr int32_t kLargestRow = 26;
	for (Control& name : dialog.controls)
	{
		if (name.kind != Kind::Text || name.text.empty() || name.area.Height() > kLargestRow) continue;
		const Control* nearest = nullptr;
		for (const Control& field : dialog.controls)
		{
			if (field.kind != Kind::Edit && field.kind != Kind::Check) continue;
			const int32_t middle = (field.area.top + field.area.bottom) / 2;
			if (field.area.left < name.area.left + name.area.Width() / 2 || middle < name.area.top || middle >= name.area.bottom) continue;
			if (!nearest || field.area.left < nearest->area.left) nearest = &field;
		}
		if (!nearest) continue;
		const int32_t move = (nearest->area.top + nearest->area.bottom - name.area.top - name.area.bottom) / 2;
		name.area.top += move;
		name.area.bottom += move;
	}
}

void Dialogs::Loosen(Dialog& dialog, int32_t top, float factor)
{
	const auto distance = [&](int32_t y) { return y <= top ? 0 : static_cast<int32_t>(std::lround(static_cast<float>(y - top) * (factor - 1.0f))); };
	const int32_t more = distance(dialog.place.Height());
	for (Control& control : dialog.controls)
	{
		const int32_t move = distance(control.area.top);
		control.area.top += move;
		control.area.bottom += move;
	}
	// It stays in the middle of the original, and covers it.
	dialog.place.top -= more / 2;
	dialog.place.bottom += more - more / 2;
}

bool Dialogs::IsBackground(const Area& picture, const Area& dialog)
{
	const int64_t size = int64_t(picture.Width()) * picture.Height();
	return size * 2 > int64_t(dialog.Width()) * dialog.Height();
}

bool Dialogs::HasGround(const Dialog& dialog)
{
	int64_t covered = 0;
	for (const Control& control : dialog.controls)
		if (control.isBackground || control.kind == Kind::Fill) covered += int64_t(control.area.Width()) * control.area.Height();
	return covered * 2 > int64_t(dialog.place.Width()) * dialog.place.Height();
}

std::vector<uint32_t> Dialogs::Tiled(const std::vector<uint32_t>& pixels, uint32_t width, uint32_t height, uint32_t toWidth, uint32_t toHeight)
{
	std::vector<uint32_t> result;
	if (width == 0 || height == 0) return result;
	result.reserve(std::size_t(toWidth) * toHeight);
	for (uint32_t y = 0; y < toHeight; ++y)
		for (uint32_t x = 0; x < toWidth; ++x) result.push_back(pixels[std::size_t(y % height) * width + x % width]);
	return result;
}

float Dialogs::ScaleOf(const Area& dialog, float wanted, float screenWidth, float screenHeight)
{
	if (dialog.Width() <= 0 || dialog.Height() <= 0) return 1.0f;
	const float largest = std::min(screenWidth / static_cast<float>(dialog.Width()), screenHeight / static_cast<float>(dialog.Height()));
	return std::max(std::min(wanted, largest), 1.0f);
}

bool Dialogs::HasLive(const Dialog& dialog)
{
	return std::any_of(dialog.controls.begin(), dialog.controls.end(), [](const Control& control) { return control.isLive; });
}

std::vector<Dialogs::Area> Dialogs::GroundOf(const Dialog& dialog)
{
	std::vector<Area> ground{ { 0, 0, dialog.place.Width(), dialog.place.Height() } };
	for (const Control& control : dialog.controls)
	{
		if (!control.isLive) continue;
		std::vector<Area> rest;
		for (const Area& area : ground)
		{
			const Area hole = Common(control.area, area);
			if (hole.Width() <= 0 || hole.Height() <= 0) { rest.push_back(area); continue; }
			// Above, below, and beside it.
			for (const Area& part : { Area{ area.left, area.top, area.right, hole.top }, Area{ area.left, hole.bottom, area.right, area.bottom },
				Area{ area.left, hole.top, hole.left, hole.bottom }, Area{ hole.right, hole.top, area.right, hole.bottom } })
				if (part.Width() > 0 && part.Height() > 0) rest.push_back(part);
		}
		ground = std::move(rest);
	}
	return ground;
}

int32_t Dialogs::WayTo(float from, float size, float wanted, float lowest, float highest)
{
	const float way = wanted < 0.0f ? std::max(wanted, std::min(lowest - from, 0.0f)) : std::min(wanted, std::max(highest - size - from, 0.0f));
	return static_cast<int32_t>(way);
}

float Dialogs::Position(float originalFrom, float originalSize, float size, float screen)
{
	const float from = originalFrom + (originalSize - size) * 0.5f;
	const float inside = std::max(std::min(from, screen - size), 0.0f);
	// A part of the original can be outside of the screen. The visible one must be covered.
	return std::min(std::max(inside, originalFrom + originalSize - size), std::max(originalFrom, 0.0f));
}
