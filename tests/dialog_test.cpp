// Tests of the dialogs without the game. Build: see .github/workflows/tests.yml.
#include "dialogs/DialogModel.h"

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
	TestScale();
	TestPosition();
	if (failures == 0) std::puts("all checks passed");
	return failures == 0 ? 0 : 1;
}
