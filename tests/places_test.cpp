// Tests of src/city/Places.cpp without the game. Build: see .github/workflows/tests.yml.
#include "city/Places.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace City;
using Theme::Layout;
using Theme::Side;

namespace
{
	constexpr float kTools = 1200.0f, kMap = 228.0f;
	constexpr Screen kScreen{ 1920.0f, 1080.0f, 1.0f };
	int failures = 0;

	void Check(bool isRight, const char* what)
	{
		if (isRight) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	bool Is(const Box& box, float left, float top, float width, float height)
	{
		const auto near = [](float a, float b) { return std::fabs(a - b) < 0.01f; };
		return near(box.left, left) && near(box.top, top) && near(box.width, width) && near(box.height, height);
	}
	bool Meet(const Box& a, const Box& b) { return a.left < b.Right() && b.left < a.Right() && a.top < b.Bottom() && b.top < a.Bottom(); }

	// The places that MOSAIC had before themes could choose them.
	void TestStandard()
	{
		const Places places = PlacesFor({}, kScreen, kTools, kMap, true);
		Check(Is(places.status, 0, 1040, 1920, 40) && Is(places.toolbar, 360, 978, 1200, 56), "the bars at the bottom");
		Check(places.top == 0 && places.bottom == 978, "the space between them");
		Check(Is(places.map, 1686, 806, 228, 228), "the map in the corner");
		Check(Is(places.windows.Place(860, 476), 530, 496, 860, 476), "a window over the toolbar");
		Check(Is(places.windows.Place(1800, 2000), 240, 0, 1440, 972), "one that is too large");
		Check(Is(places.items.Place(500, 68), 710, 904, 500, 68), "the items of a tool");
		Check(places.dataViews.side == Side::Right && places.dataViews.top == 48 && places.dataViews.bottom == 732, "data views over the map");
		Check(places.population.side == Side::Left && places.population.top == 48, "population");
		Check(PlacesFor({}, kScreen, kTools, kMap, false).windows.left == 0, "nothing is kept free for a hidden map");
	}

	void TestNarrow()
	{
		const Places places = PlacesFor({}, { 1024, 768, 1.0f }, 1280, kMap, true);
		Check(Is(places.toolbar, 0, 768 - 46 - 44.8f, 1024, 44.8f), "a smaller toolbar");
		Check(places.map.Bottom() == 768 - 102 - 6, "the map over it");
	}

	void TestTop()
	{
		Layout layout;
		layout.isStatusOnTop = true;
		layout.toolbar = { true, Side::Left };
		const Places places = PlacesFor(layout, kScreen, kTools, kMap, true);
		Check(Is(places.status, 0, 0, 1920, 40) && Is(places.toolbar, 6, 46, 1200, 56), "both bars at the top");
		Check(places.top == 102 && places.bottom == 1080, "nothing at the bottom");
		Check(Is(places.map, 1686, 846, 228, 228), "the map at the lowest edge");
		Check(Is(places.windows.Place(860, 476), 530, 108, 860, 476), "a window hangs from the toolbar");
		Check(Is(places.items.Place(500, 68), 6, 108, 500, 68), "the items begin with the toolbar");
		Check(places.dataViews.top == 108, "no headlines at the top");
		layout.isStatusOnTop = false;
		Check(Is(PlacesFor(layout, kScreen, kTools, kMap, true).toolbar, 6, 6, 1200, 56), "the toolbar alone");
	}

	// What the player chooses for a game window under the taskbar.
	void TestEdges()
	{
		using Theme::Edge;
		Layout theme;
		theme.toolbar = { false, Side::Left };
		theme.population = Side::Right;
		const Layout top = Theme::With(theme, Edge::Top);
		Check(top.isStatusOnTop && top.toolbar.isTop && top.map.isTop && top.toolbar.side == Side::Left && top.map.side == Side::Right && top.population == Side::Right, "all to the top, at the sides of the theme");
		const Places places = PlacesFor(top, kScreen, kTools, kMap, true);
		Check(places.bottom == 1032 && places.windows.bottom <= 1032 && places.dataViews.bottom <= 1032 && places.map.Bottom() <= 1032, "nothing under the taskbar");
		Check(PlacesFor(top, { 1920, 1080, 1.0f, 60.0f }, kTools, kMap, true).bottom == 1020, "a higher taskbar");
		Check(PlacesFor({}, { 1920, 1080, 1.0f, 60.0f }, kTools, kMap, true).bottom == 978, "it does not count with the bars at the bottom");
		Check(WayOutOfBars({ 900, 1080 }, { 900, 1080 }, 102, 1032) == -48, "windows of the game neither");
		theme.isStatusOnTop = theme.toolbar.isTop = true;
		theme.map = { true, Side::Left };
		const Layout bottom = Theme::With(theme, Edge::Bottom);
		Check(!bottom.isStatusOnTop && !bottom.toolbar.isTop && !bottom.map.isTop && bottom.map.side == Side::Right && !bottom.isBottomFree, "all to the bottom, but no map at the lower left");
		Check(Theme::With(theme, Edge::AsTheme).map.side == Side::Left, "as the theme");
		for (const Edge edge : { Edge::AsTheme, Edge::Top, Edge::Bottom }) Check(Theme::ParseEdge(Theme::Written(edge)) == edge, "written and read");
		Check(Theme::ParseEdge("") == Edge::AsTheme && Theme::ParseEdge("left") == Edge::AsTheme, "nothing chosen yet");
	}

	// Between 102 and 978 is free.
	void TestGameWindows()
	{
		const auto move = [](Span whole, Span seen) { return WayOutOfBars(whole, seen, 102, 978); };
		Check(move({ 200, 500 }, { 200, 500 }) == 0 && move({ 102, 978 }, { 102, 978 }) == 0, "a window that is free already");
		Check(move({ 900, 1080 }, { 900, 1080 }) == -102, "up");
		Check(move({ 0, 300 }, { 0, 300 }) == 102, "down");
		Check(move({ 0, 300 }, { 150, 300 }) == 0, "a group of which nothing is under the bar");
		Check(move({ 0, 1080 }, { 40, 240 }) == 62, "a group as high as the screen, with something under the bar");
		Check(move({ 0, 1080 }, { 0, 1080 }) == 0, "larger than the room");
		Check(WayOutOfBars({ -20, 100 }, { -20, 100 }, 0, 978) == 0, "without a bar at the top");
		// Once out of the way it stays there, and nothing that fitted is moved over the other bar.
		for (int top = -50; top < 1080; top += 7)
			for (int height = 20; height < 1100; height += 61)
				for (int inner = 0; inner < height; inner += 53)
				{
					const Span whole{ top, top + height }, seen{ top + inner, top + height };
					const int way = move(whole, seen);
					Check(move({ whole.top + way, whole.bottom + way }, { seen.top + way, seen.bottom + way }) == 0, "only once");
				}
	}

	// Whatever a theme chooses, nothing lies on something else, and everything is on the screen.
	void TestAll()
	{
		for (const Screen& screen : { kScreen, Screen{ 2560, 1600, 1.48f }, Screen{ 1280, 1024, 0.95f }, Screen{ 1024, 768, 0.75f } })
			for (int n = 0; n < 2 * 6 * 3 * 2 * 3; ++n)
			{
				Layout layout;
				layout.isStatusOnTop = n % 2 == 1;
				layout.toolbar = { n / 2 % 2 == 1, static_cast<Side>(n / 4 % 3) };
				const int map = n / 12 % 3;
				layout.map = { map > 0, map == 2 ? Side::Left : Side::Right };
				layout.population = n / 36 % 2 ? Side::Right : Side::Left;
				layout = Theme::With(layout, static_cast<Theme::Edge>(n / 72));
				const float scale = screen.scale;
				const Places places = PlacesFor(layout, screen, kTools * scale, kMap * scale, true);
				const auto boxOf = [&](const Column& column, float width, float height) {
					return Box{ column.side == Side::Left ? 16 * scale : screen.width - (16 + width) * scale, column.top, width * scale, height > 0 ? height * scale : column.bottom - column.top }; };
				const Box windows = places.windows.Place(860 * scale, 476 * scale), items = places.items.Place(700 * scale, 102 * scale);
				const Box views = boxOf(places.dataViews, 300, 0), population = boxOf(places.population, 380, 500);
				for (const Box& box : { places.status, places.toolbar, places.map, windows, items, views })
					Check(box.left >= -0.01f && box.top >= -0.01f && box.Right() <= screen.width + 0.01f && box.Bottom() <= screen.height + 0.01f && box.width > 0, "on the screen");
				Check(!Meet(places.status, places.toolbar) && !Meet(places.status, places.map) && !Meet(places.toolbar, places.map), "bars and map");
				Check(!Meet(windows, places.toolbar) && !Meet(windows, places.status) && !Meet(windows, places.map), "windows");
				Check(!Meet(items, places.toolbar) && !Meet(items, places.status) && !Meet(items, places.map), "items");
				Check(!Meet(views, places.map) && !Meet(views, places.toolbar) && !Meet(views, places.status) && !Meet(views, population), "data views");
				Check(!Meet(population, places.toolbar) && !Meet(population, places.status) && !(layout.map.isTop && Meet(population, places.map)), "population");
				Check(views.height >= 300 * scale, "room for the list of the data views");
			}
	}
}

int main()
{
	TestGameWindows();
	TestStandard();
	TestNarrow();
	TestTop();
	TestEdges();
	TestAll();
	if (failures == 0) std::puts("all checks passed");
	return failures == 0 ? 0 : 1;
}
