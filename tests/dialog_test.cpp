// Tests of the dialogs without the game. Build: see .github/workflows/tests.yml.
#include "core/Pixels.h"
#include "dialogs/DialogModel.h"

#include <cstdlib>
#include <algorithm>
#include <cstdio>

using namespace Dialogs;

namespace
{
	int failures = 0;

	void Check(bool isRight, const char* what)
	{
		if (isRight) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	void TestTones()
	{
		// Colours of the query windows of SimCity_1.dat.
		Check(ToneOf(0x3F4967) == Tone::Plain && ToneOf(0x001054) == Tone::Plain && ToneOf(0x000000) == Tone::Plain, "normal texts");
		Check(ToneOf(0xFFFFFF) == Tone::Plain && ToneOf(0x666666) == Tone::Plain, "white and grey");
		Check(ToneOf(0x770000) == Tone::Bad && ToneOf(0xFF0000) == Tone::Bad, "red");
		Check(ToneOf(0x008000) == Tone::Good, "green");
		Check(ToneOf(0xFFC000) == Tone::Other && ToneOf(0x0000FF) == Tone::Other, "yellow and a strong blue");
	}

	void TestBackground()
	{
		const Area dialog{ 0, 0, 300, 200 };
		Check(IsBackground({ 0, 0, 300, 200 }, dialog) && IsBackground({ 10, 10, 290, 190 }, dialog), "behind everything");
		Check(!IsBackground({ 147, 46, 267, 68 }, dialog), "stars");
	}

	void TestHint()
	{
		Check(HintOf("Query| Shows more") == "Query\nShows more", "title and text");
		Check(HintOf("Query") == "Query" && HintOf("Query|") == "Query" && HintOf("|Text") == "Text" && HintOf("").empty(), "only one of them");
		Check(IsBlank("  ") && IsBlank("") && !IsBlank(" Quit "), "a caption of spaces");
	}

	void TestCanvas()
	{
		const Area common = Common({ 10, 10, 700, 64 }, { 0, 15, 676, 48 });
		Check(common.left == 10 && common.top == 15 && common.right == 676 && common.bottom == 48, "the visible part");
		Check(Common({ 0, 0, 10, 10 }, { 20, 0, 30, 10 }).Width() <= 0, "nothing in common");

		const uint32_t paper = 0xFFE5E0DA, ink = 0xFF000000, blue = 0xFFC81E1E, green = 0xFF309030, nothing = 0x00FF00FF;
		std::vector<uint32_t> page(20, paper);
		page[3] = ink; page[7] = blue; page[9] = nothing;
		Check(IsPaper(page), "a page of text");
		Check(!IsPaper({ green, green, paper }) && !IsPaper({ nothing }) && !IsPaper({}), "a map, and nothing at all");
		const std::vector<uint32_t> original = page;
		Recolour(page, 0xFF161312, 0xFFFFFFFF);
		Check((page[0] & 0xFF) < 40 && (page[0] >> 24) == 0xFF, "dark paper");
		Check((page[3] & 0xFF) > 220, "light letters");
		Check((page[7] >> 16 & 0xFF) > (page[7] & 0xFF) + 60, "a blue link stays blue");
		Check(page[9] == nothing, "what is transparent stays so");
		page = original;
		Recolour(page, 0xFFF8F6F5, 0xFF1E1410);
		Check((page[0] & 0xFF) > 235 && (page[0] >> 16 & 0xFF) > 235, "paper on the light window of a theme");
		Check((page[3] & 0xFF) < 30 && (page[7] >> 16 & 0xFF) > (page[7] & 0xFF) + 60, "dark letters and a blue link there");
	}

	void TestArt()
	{
		// 10 by 40 pixels on the colour of the original windows: 96 of them are the edge.
		const uint32_t paper = 0xFFE3E8DE, nearly = 0xFFE7EBDE, rounded = 0xFFE0E8D8, ink = 0xFF000000, white = 0xFFFFFFFF, red = 0xFF1010C0;
		constexpr uint32_t kWidth = 10;
		constexpr std::size_t kSize = 400;
		const auto filled = [&](uint32_t colour, std::size_t begin, std::size_t count) {
			std::vector<uint32_t> art(kSize, paper);
			std::fill_n(art.begin() + static_cast<std::ptrdiff_t>(begin), count, colour);
			return art; };
		std::vector<uint32_t> skyline = filled(ink, 200, 30);
		skyline[0] = nearly;
		skyline[5] = rounded;
		Check(IsArtOnPaper(skyline, kWidth), "a drawing that should disappear into the window around it");
		Check(IsArtOnPaper(filled(ink, 200, 120), kWidth) && !IsArtOnPaper(filled(ink, 200, 121), kWidth), "up to a quarter of the edge is ink");
		Check(!IsArtOnPaper(std::vector<uint32_t>(kSize, white), kWidth), "a photo on white");
		Check(!IsArtOnPaper(std::vector<uint32_t>(kSize, ink), kWidth), "a dark banner");
		Check(!IsArtOnPaper(std::vector<uint32_t>(kSize, paper & 0x00FFFFFF), kWidth), "transparent at the edge");
		Check(IsArtOnPaper(filled(red, 200, 40), kWidth) && !IsArtOnPaper(filled(red, 200, 41), kWidth), "one with colours stays as it is");
		// The rating strips of the query windows, such as the apples of a school, are 120 by 22.
		Check(!IsArtOnPaper(std::vector<uint32_t>(120 * 22, paper), 120), "a rating of the game never changes");
		Check(!IsArtOnPaper(std::vector<uint32_t>(390, paper), kWidth) && IsArtOnPaper(std::vector<uint32_t>(400, paper), kWidth), "40 pixels high");
		Check(!IsArtOnPaper({}, 0) && !IsArtOnPaper({ paper }, 0), "nothing");
	}

	void TestGround()
	{
		const std::vector<uint32_t> tile{ 1, 2, 3, 4 };
		Check(Tiled(tile, 2, 2, 3, 3) == std::vector<uint32_t>{ 1, 2, 1, 3, 4, 3, 1, 2, 1 }, "side by side");
		Check(Tiled(tile, 2, 2, 1, 1) == std::vector<uint32_t>{ 1 }, "larger than its place");
		Check(Tiled({}, 0, 0, 2, 2).empty(), "no picture");

		Dialog dialog;
		dialog.place = { 50, 50, 150, 150 };
		Control part;
		part.area = { 0, 0, 100, 40 };
		part.kind = Kind::Fill;
		dialog.controls.push_back(part);
		Check(!HasGround(dialog), "a band only");
		part.kind = Kind::Picture;
		part.area = { 0, 40, 100, 80 };
		dialog.controls.push_back(part);
		Check(!HasGround(dialog), "a picture in front");
		dialog.controls.back().isBackground = true;
		Check(HasGround(dialog), "a band and a picture behind");
	}

	void TestLook()
	{
		Check(!ParseLook("Close") && !ParseLook("") && !ParseLook("mosaic") && !ParseLook("Mosaic tiles: 5"), "other captions");
		const auto header = ParseLook("mosaic: header=2A6FB0");
		Check(header && header->header == 0x2A6FB0u && !header->hasOwnBackground && !header->isOriginal && header->problem.empty(), "a colour for the title");
		const auto both = ParseLook("  MOSAIC:header = #2a6fb0 ; Background = Own;");
		Check(both && both->header == 0x2A6FB0u && both->hasOwnBackground && both->problem.empty(), "spaces, capitals and a last semicolon");
		const auto original = ParseLook("mosaic: window=original");
		Check(original && original->isOriginal && !original->header, "the window of the game");
		for (const char* wrong : { "mosaic: header=red", "mosaic: header=2A6FB", "mosaic: header", "mosaic: colour=2A6FB0", "mosaic: background=mine", "mosaic:" })
			Check(ParseLook(wrong) && !ParseLook(wrong)->problem.empty(), wrong);
		const auto half = ParseLook("mosaic: header=red; background=own");
		Check(half && half->hasOwnBackground && half->problem.find("header=red") != std::string::npos, "the rest still counts");
	}

	void TestWindow()
	{
		// The panel of the advisors: 840 by 144, with the picture of its background at the right.
		Dialog dialog;
		dialog.place = { 140, 613, 980, 757 };
		dialog.controls.resize(2);
		dialog.controls[0].area = { 300, 11, 786, 35 };
		dialog.controls[1].kind = Kind::Picture;
		dialog.controls[1].area = { 261, 33, 285, 57 };
		Check(!TakesMouse(dialog), "nothing to click");
		Trim(dialog, { 286, 6, 832, 136 });
		Check(dialog.place.left == 401 && dialog.place.top == 619 && dialog.place.right == 972 && dialog.place.bottom == 749, "only what is seen");
		Check(dialog.controls[0].area.left == 39 && dialog.controls[0].area.top == 5, "the controls stay where they were on the screen");
		dialog.controls[0].kind = Kind::Canvas;
		Check(TakesMouse(dialog), "a page of text has links");
		dialog.controls[0].takesMouse = false;
		Check(!TakesMouse(dialog), "one that the original lets the mouse through");
		// The game makes a canvas as large as the window for what it may paint one day.
		Dialog advisors;
		advisors.place = { 0, 0, 840, 144 };
		advisors.controls.resize(1);
		advisors.controls[0].area = { 0, 0, 840, 144 };
		advisors.controls[0].isOnlyIfPainted = true;
		Trim(advisors, { 286, 6, 832, 136 });
		Check(advisors.place.left == 286 && advisors.place.Width() == 546, "an empty canvas does not count");
		// The options: a group in the middle of a window as large as the screen.
		Dialog options;
		options.place = { 0, 0, 2560, 1600 };
		options.controls.resize(1);
		options.controls[0].area = { 1045, 565, 1507, 592 };
		Trim(options, { 1033, 558, 1528, 993 });
		Check(options.place.left == 1033 && options.place.Width() == 495 && options.controls[0].area.top == 7, "a group in a window as large as the screen");
		Dialog empty;
		empty.place = { 5, 5, 25, 25 };
		Trim(empty, {});
		Check(empty.place.left == 5 && empty.place.Width() == 20, "nothing in it");
		Check(HasOneColour({ 1, 1, 1 }) && !HasOneColour({ 1, 2 }) && HasOneColour({}), "one colour");
	}

	void TestPixels()
	{
		// A panel that begins in the middle of its picture.
		const auto isSeen = [](int32_t x, int32_t y) { return x >= 3 && x < 7 && y >= 2 && y < 5; };
		const auto seen = FindSeen({ 0, 0, 10, 8 }, isSeen);
		Check(seen && seen->left == 3 && seen->top == 2 && seen->right == 7 && seen->bottom == 5, "only what is seen of a picture");
		Check(!FindSeen({ 0, 0, 3, 8 }, isSeen), "nothing is seen");
		Check(!FindSeen({ 4, 4, 4, 4 }, isSeen), "an empty picture");
		std::vector<uint32_t> hidden{ 0, 0, 0 }, forgotten{ 0x112233, 0x445566, kNoPixel }, oneBit{ 0x84112233, 0x00445566 }, smooth{ 0xFF000001, 0x40000002 };
		CompleteAlpha(hidden);
		Check(hidden[0] == 0, "an invisible area to click on");
		CompleteAlpha(forgotten);
		Check(forgotten[0] == 0xFF112233 && forgotten[1] == 0xFF445566 && forgotten[2] == kNoPixel, "an image without any alpha");
		CompleteAlpha(oneBit);
		Check(oneBit[0] == 0xFF112233 && oneBit[1] == 0x00445566, "one bit of alpha");
		CompleteAlpha(smooth);
		Check(smooth[1] == 0x40000002, "an image with alpha stays");
		std::vector<uint32_t> text{ kNoPixel, kNoPixel, kNoPixel, 0xFF301010 }, light{ kNoPixel, kNoPixel, 0xFFFFFFFF }, face{ 0xFF101010, 0xFF101010, kNoPixel };
		Check(FillPaper(text) && IsPaper(text) && text[3] == 0xFF301010, "dark text with nothing behind it");
		Check(!FillPaper(light) && light[0] == kNoPixel && !FillPaper(face), "white text and a picture stay");
		std::vector<uint32_t> shadow(20, kNoPixel), chart(20, kNoPixel);
		shadow[0] = shadow[1] = 0xFFFFFFFF; shadow[2] = 0xFF000000;
		chart[0] = chart[1] = 0xFF2020D0; chart[2] = 0xFF101010;
		Check(!FillPaper(shadow) && !FillPaper(chart), "white text with a shadow, and coloured lines, stay");
		Check(IconOf(0xCA2AEDCC, 0) == "news" && IconOf(0x12345678, 0).empty(), "the icon of a button");
		Check(IconOf(0x4BB92C1F, 0) == "close" && IconOf(0x4BB92C1F, 0x6BB92BCA) == "expand", "a button that is another one in the small legend");
	}

	void TestWithoutMouse()
	{
		Control button;
		button.kind = Kind::Button;
		DisableWithoutMouse(button);
		Check(button.isEnabled, "an ordinary button");
		button.takesMouse = false;
		DisableWithoutMouse(button);
		Check(!button.isEnabled, "a button that the mouse does not reach is switched off");
		Dialog dialog;
		dialog.controls.push_back(button);
		Check(!TakesMouse(dialog), "nothing to click");
		Control label;
		label.kind = Kind::Button;
		label.isLabel = true;
		label.takesMouse = false;
		DisableWithoutMouse(label);
		Check(label.isEnabled, "a text keeps its colour");
	}

	void TestRows()
	{
		// As the window that founds a city.
		Dialog dialog;
		dialog.place = { 100, 100, 534, 334 };
		dialog.controls.resize(3);
		dialog.controls[0].text = "City Name";
		dialog.controls[0].area = { 17, 41, 169, 66 };
		dialog.controls[1].kind = Kind::Edit;
		dialog.controls[1].area = { 171, 41, 415, 60 };
		dialog.controls[2].kind = Kind::Button;
		dialog.controls[2].area = { 9, 197, 189, 227 };
		Loosen(dialog, 34, 1.25f);
		Check(dialog.place.top == 75 && dialog.place.bottom == 359, "larger, around the original");
		Check(dialog.controls[1].area.top == 43 && dialog.controls[1].area.Height() == 19, "a field near the title keeps its size");
		Check(dialog.controls[2].area.top == 238 && dialog.controls[2].area.bottom <= dialog.place.Height(), "the buttons are still inside");
		AlignNames(dialog);
		const Area name = dialog.controls[0].area, field = dialog.controls[1].area;
		Check(std::abs(name.top + name.bottom - field.top - field.bottom) <= 1, "a name in the middle of its field");
		Check(dialog.controls[2].area.top == 238, "only names move");
	}

	void TestStack()
	{
		const Placed bar{ 1, { 139, 613, 1020, 752 } }, sims{ 2, { 149, 613, 1010, 747 } }, news{ 3, { 130, 10, 570, 60 } };
		std::vector<uint64_t> stack;
		Check(UpdateStack(stack, { bar, sims }) && stack == std::vector<uint64_t>{ 1, 2 }, "two new windows");
		Check(UpdateStack(stack, { bar, sims, news }) && stack.front() == 3, "a new one that is far from the others may be behind them");
		Check(UpdateStack(stack, { sims, news }) && stack == std::vector<uint64_t>{ 3, 2 }, "one closed");
		Check(UpdateStack(stack, { bar, sims, news }) && stack.front() == 1, "a new one behind the others");
		stack = { 1 };
		Check(!UpdateStack(stack, { bar, sims }) && stack == std::vector<uint64_t>{ 1, 2 }, "a new one in front: all must be made new");
	}

	void TestLive()
	{
		Dialog dialog;
		dialog.place = { 50, 50, 150, 110 };
		Check(GroundOf(dialog).size() == 1 && !HasLive(dialog), "nothing open");
		for (const int32_t left : { 10, 60 })
		{
			Control face;
			face.kind = Kind::Canvas;
			face.isLive = true;
			face.area = { left, 20, left + 30, 50 };
			dialog.controls.push_back(face);
		}
		Check(HasLive(dialog), "two faces");
		const std::vector<Area> ground = GroundOf(dialog);
		int covered = 0;
		bool isRight = true;
		for (int32_t y = 0; y < 60; ++y)
			for (int32_t x = 0; x < 100; ++x)
			{
				int count = 0;
				for (const Area& part : ground) if (x >= part.left && x < part.right && y >= part.top && y < part.bottom) ++count;
				const bool isOpen = y >= 20 && y < 50 && ((x >= 10 && x < 40) || (x >= 60 && x < 90));
				isRight = isRight && count == (isOpen ? 0 : 1);
				covered += count;
			}
		Check(isRight && covered == 100 * 60 - 2 * 30 * 30, "everything once, but not the faces");
	}

	void TestMove()
	{
		Check(WayTo(100, 300, 20, 0, 1000) == 20 && WayTo(100, 300, -20, 0, 1000) == -20, "as the mouse");
		Check(WayTo(690, 300, 50, 0, 1000) == 10 && WayTo(15, 300, -50, 0, 1000) == -15, "up to the edges");
		Check(WayTo(900, 300, 50, 0, 1000) == 0 && WayTo(900, 300, -50, 0, 1000) == -50, "one that stands out can only come back");
		Check(WayTo(0, 1200, 5, 0, 1000) == 0 && WayTo(0, 1200, -5, 0, 1000) == 0, "one larger than the screen");
	}

	void TestScale()
	{
		const Area dialog{ 100, 100, 392, 384 };
		Check(ScaleOf(dialog, 1.5f, 1920, 1080) == 1.5f, "as the other windows");
		Check(ScaleOf(dialog, 0.75f, 1024, 768) == 1.0f, "never smaller than the original, which would be seen");
		Check(ScaleOf({ 0, 0, 800, 600 }, 3.0f, 1600, 900) == 1.5f, "not larger than the screen");
		Check(ScaleOf({ 0, 0, 0, 0 }, 2.0f, 800, 600) == 1.0f, "an empty dialog");
	}

	void TestPosition()
	{
		Check(Position(800, 300, 450, 1920) == 725, "in the middle of the original");
		Check(Position(0, 300, 450, 1920) == 0, "at the left");
		Check(Position(1620, 300, 450, 1920) == 1470, "at the right");
		Check(Position(700, 300, 300, 800) == 700, "covers an original that is partly outside");
	}
}

int main()
{
	TestTones();
	TestBackground();
	TestHint();
	TestCanvas();
	TestArt();
	TestLook();
	TestGround();
	TestWindow();
	TestPixels();
	TestWithoutMouse();
	TestRows();
	TestStack();
	TestLive();
	TestMove();
	TestScale();
	TestPosition();
	if (failures == 0) std::puts("all checks passed");
	return failures == 0 ? 0 : 1;
}
