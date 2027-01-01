#include "dialogs/DialogModel.h"

#include <algorithm>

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

std::string Dialogs::HintOf(const std::string& tip)
{
	const std::size_t bar = tip.find('|');
	if (bar == std::string::npos) return tip;
	std::size_t text = bar + 1;
	while (text < tip.size() && tip[text] == ' ') ++text;
	if (bar == 0) return tip.substr(text);
	return text == tip.size() ? tip.substr(0, bar) : tip.substr(0, bar) + "\n" + tip.substr(text);
}

bool Dialogs::IsBackground(const Area& picture, const Area& dialog)
{
	const int64_t size = int64_t(picture.Width()) * picture.Height();
	return size * 2 > int64_t(dialog.Width()) * dialog.Height();
}

float Dialogs::ScaleOf(const Area& dialog, float wanted, float screenWidth, float screenHeight)
{
	if (dialog.Width() <= 0 || dialog.Height() <= 0) return 1.0f;
	const float largest = std::min(screenWidth / static_cast<float>(dialog.Width()), screenHeight / static_cast<float>(dialog.Height()));
	return std::max(std::min(wanted, largest), 1.0f);
}

float Dialogs::Position(float originalFrom, float originalSize, float size, float screen)
{
	const float from = originalFrom + (originalSize - size) * 0.5f;
	const float inside = std::max(std::min(from, screen - size), 0.0f);
	// A part of the original can be outside of the screen. The visible one must be covered.
	return std::min(std::max(inside, originalFrom + originalSize - size), std::max(originalFrom, 0.0f));
}
