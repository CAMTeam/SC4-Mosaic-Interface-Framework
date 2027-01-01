// Tests of src/map/MapModel.cpp. Build: see the "windows" job of .github/workflows/tests.yml.

#include "map/MapModel.h"

#include <cmath>
#include <cstdio>

using namespace Map;

namespace
{
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		if (ok) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	bool Near(Point a, Point b) { return std::fabs(a.x - b.x) < 1e-5f && std::fabs(a.y - b.y) < 1e-5f; }

	void TestTurn()
	{
		const Point city{ 0.1f, 0.3f };
		for (uint32_t turn = 0; turn < 4; ++turn)
			Check(Near(MapToCity(CityToMap(city, turn), turn), city), "there and back");
		Check(Near(CityToMap(city, 0), city), "no turn");
		// 0x007A7325: with the first bit, x = -y and y = x of the point on the map, both from the middle.
		Check(Near(MapToCity({ 0.1f, 0.3f }, 1), { 0.7f, 0.1f }), "a quarter");
		Check(Near(MapToCity({ 0.1f, 0.3f }, 2), { 0.9f, 0.7f }), "a half");
		Check(Near(MapToCity({ 0.1f, 0.3f }, 3), { 0.3f, 0.9f }), "three quarters");
	}

	void TestColours()
	{
		Cell cell;
		const uint32_t ground = ColourOf(cell);
		Check(ground >> 24 == 255, "no holes in the map");
		cell.slope = 5.0f;
		Check(ColourOf(cell) != ground, "slopes are visible");
		cell.zone = 1;
		const uint32_t zone = ColourOf(cell);
		cell.network = true;
		const uint32_t road = ColourOf(cell);
		Check(road != zone && zone != ground, "a road is over its zone");
		cell.waterDepth = 1.0f;
		Check(ColourOf(cell) != road, "water is over everything");
		Cell strange;
		strange.zone = 999;
		Check(ColourOf(strange) == ground, "a zone of another plugin");
	}

	void TestPicture()
	{
		Picture picture;
		uint32_t cells = 0;
		const auto read = [&](uint32_t, uint32_t) { ++cells; return Cell(); };
		Check(!picture.Advance(10, read) && cells == 0, "no city");
		picture.Reset(4, 3);
		Check(!picture.Advance(10, read) && cells == 10, "a part");
		Check(picture.Advance(10, read) && cells == 12, "the rest, and no further");
		uint32_t lastX = 0, lastZ = 0;
		picture.Advance(7, [&](uint32_t x, uint32_t z) { lastX = x; lastZ = z; return Cell(); });
		Check(lastX == 2 && lastZ == 1, "row after row, from the start again");
	}
}

int main()
{
	TestTurn();
	TestColours();
	TestPicture();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
