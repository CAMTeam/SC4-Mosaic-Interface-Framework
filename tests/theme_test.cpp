// Tests of the theme files without the game. Build: see .github/workflows/tests.yml. Argument: a theme that sets everything.
#include "core/ThemeFile.h"

#include <cstdio>
#include <fstream>
#include <sstream>

using namespace Theme;

namespace
{
	int failures = 0;

	void Check(bool isRight, const char* what)
	{
		if (isRight) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	void TestValues()
	{
		const Palette standard;
		const File file = Parse("\xEF\xBB\xBF; a comment\r\n\r\nname = My theme\r\n  PANEL=#102030\r\nbad = #01020304 \r\nfont = Verdana Bold.ttf\r\nage-teens = #aabbcc");
		Check(file.problems.empty() && file.name == "My theme" && file.font == "Verdana Bold.ttf", "name and font");
		Check(file.palette.panel == ((standard.panel & IM_COL32_A_MASK) | IM_COL32(0x10, 0x20, 0x30, 0)), "a colour alone keeps how solid it was");
		Check(file.palette.bad == IM_COL32(1, 2, 3, 4), "with the two last digits");
		Check(file.palette.ages[1] == IM_COL32(0xAA, 0xBB, 0xCC, 255) && file.palette.ages[0] == standard.ages[0], "one of a list");
		Check(file.palette.text == standard.text, "what is left out stays");
	}

	void TestAccent()
	{
		const Palette standard;
		const Palette only = Parse("accent = #FF8000").palette;
		Check(only.open == ((standard.open & IM_COL32_A_MASK) | IM_COL32(0xFF, 0x80, 0, 0)) && (only.folder & 0xFFFFFF) == (only.accent & 0xFFFFFF), "buttons that are down follow the accent");
		const Palette both = Parse("open = #00FF0080\naccent = #FF8000").palette;
		Check(both.open == IM_COL32(0, 255, 0, 128), "unless the theme has a colour for them");
	}

	void TestMistakes()
	{
		const Palette standard;
		const File file = Parse("panel\nborder = #102030\ntext = red\ntext = #12345\ntext = #1234567G\nfont = ..\\evil.ttf\nfont = a.exe\naccent = #010203");
		Check(file.problems.size() == 7 && file.problems[0].find("1") != std::string::npos && file.problems[1].find("border") != std::string::npos, "every mistake with its line");
		Check(file.palette.text == standard.text && file.font.empty() && file.palette.accent == IM_COL32(1, 2, 3, 255), "the other lines still count");
		Check(Parse("").problems.empty() && Parse("").name.empty(), "an empty text");
		std::string many;
		for (int n = 0; n < 1000; ++n) many += "nonsense\n";
		Check(Parse(many).problems.size() <= 20, "not a log without end");
	}

	void TestGround()
	{
		Check(!IsLight(Palette().panel) && IsLight(IM_COL32(245, 246, 248, 200)), "light or dark");
	}

	// The example must name everything, so that creators can copy it.
	void TestExample(const char* path)
	{
		std::ifstream stream(path, std::ios::binary);
		std::stringstream text;
		text << stream.rdbuf();
		const std::string example = text.str();
		const File file = Parse(example);
		for (const std::string& problem : file.problems) std::printf("%s\n", problem.c_str());
		Check(!example.empty() && file.problems.empty() && !file.name.empty(), "the example has no mistakes");
		for (const std::string_view name : ColourNames()) Check(example.find("\n" + std::string(name) + " = #") != std::string::npos, std::string(name).c_str());
	}
}

int main(int count, char** arguments)
{
	if (count < 2) return 2;
	TestValues();
	TestAccent();
	TestMistakes();
	TestGround();
	TestExample(arguments[1]);
	if (failures == 0) std::puts("all checks passed");
	return failures == 0 ? 0 : 1;
}
