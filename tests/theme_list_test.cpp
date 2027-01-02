// Tests of src/themes/ThemeList.cpp without the game. Build: see .github/workflows/tests.yml.
#include "themes/ThemeList.h"

#include <cstdio>

using namespace Themes;

namespace
{
	int failures = 0;

	void Check(bool isRight, const char* what)
	{
		if (isRight) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	void TestList()
	{
		const auto entry = [](uint32_t id, const char* name) { Entry one; one.id = id; one.file.name = name; return one; };
		const std::vector<Entry> themes = Arrange({ entry(5, "orange"), entry(0xAB, ""), entry(7, "Light"), entry(3, "Orange") });
		Check(themes.size() == 5 && themes[0].id == kStandard && themes[0].file.name == "MOSAIC", "MOSAIC is always there, and first");
		Check(themes[1].file.name == "0x000000AB" && themes[2].id == 7 && themes[3].id == 3 && themes[4].id == 5, "by name, capitals or not");
		Check(Find(themes, 7).file.name == "Light" && Find(themes, 99).id == kStandard, "a theme that is gone");
		const std::vector<Entry> twice = Arrange({ entry(7, "Light"), entry(5, "Orange"), entry(7, "Light") });
		Check(twice.size() == 3 && twice[1].id == 7 && twice[2].id == 5, "the same theme in two files");
		Check(Arrange({}).size() == 1, "no themes");
	}

	void TestWritten()
	{
		Check(Written(0x6E66DCCA) == "0x6E66DCCA" && Parse("0x6E66DCCA") == 0x6E66DCCA && Parse(Written(1)) == 1, "there and back");
		Check(Written(kStandard) == "MOSAIC" && Parse("MOSAIC") == kStandard, "MOSAIC");
		for (const char* wrong : { "", "0x", "12", "0xG", "0x123456789", "0x12 ", "-1" }) Check(Parse(wrong) == kStandard, wrong);
	}

	void TestCorner()
	{
		const City::Box topRight{ 1870, 6, 44, 44 }, bottomRight{ 1870, 1030, 44, 44 };
		const auto at = [](const std::vector<City::Box>& taken, std::optional<City::Box> last = {}) { return FreeCorner(taken, last, 1920, 1080, 44, 6); };
		const auto isSame = [](const City::Box& a, const City::Box& b) { return a.left == b.left && a.top == b.top; };
		Check(isSame(at({}), topRight), "nothing in the way");
		const City::Box bar{ 0, 0, 1920, 60 };
		Check(isSame(at({ bar }), bottomRight), "a bar at the top");
		Check(isSame(at({}, bottomRight), bottomRight), "it does not jump back");
		Check(isSame(at({ City::Box{ 1800, 900, 120, 180 } }, bottomRight), topRight), "unless something opens there");
		Check(isSame(at({}, City::Box{ 500, 1030, 44, 44 }), topRight), "after a change of the screen");
		Check(isSame(at({ City::Box{ 0, 0, 1920, 1080 } }), topRight), "no place at all");
	}
}

int main()
{
	TestList();
	TestWritten();
	TestCorner();
	if (failures == 0) std::puts("all checks passed");
	return failures == 0 ? 0 : 1;
}
