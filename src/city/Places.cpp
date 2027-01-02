#include "city/Places.h"

#include <algorithm>

namespace
{
	using namespace City;
	using Theme::Side;

	constexpr float kUnderHeadlines = 48.0f;   // at scale 1. They are at the edge without the toolbar
}

Box City::Room::Place(float width, float height) const
{
	const float w = std::min(width, right - left), h = std::min(height, bottom - top);
	const float x = side == Side::Left ? left : side == Side::Right ? right - w : left + (right - left - w) * 0.5f;
	return { x, hangs ? top : bottom - h, w, h };
}

Places City::PlacesFor(const Theme::Layout& layout, const Screen& screen, float toolbarWidth, float mapSize, bool isMapOpen)
{
	const float scale = screen.scale, gap = BarSize::kGap * scale;
	const float mapColumn = mapSize + gap * 2.0f;
	const Theme::Corner& tools = layout.toolbar;
	Places places;

	const auto statusAt = [&](bool isTop) { return layout.isStatusOnTop == isTop ? BarSize::kStatus * scale : 0.0f; };
	const auto barsAt = [&](bool isTop) { return statusAt(isTop) + (tools.isTop == isTop ? BarSize::kToolbar * scale + gap : 0.0f); };
	places.top = barsAt(true);
	places.bottom = screen.height - barsAt(false) - (layout.isBottomFree ? std::max(BarSize::kTaskbar * scale, screen.taskbar) : 0.0f);
	places.status = { 0.0f, layout.isStatusOnTop ? 0.0f : screen.height - BarSize::kStatus * scale, screen.width, BarSize::kStatus * scale };

	// A narrow window gets smaller buttons rather than buttons outside of it.
	const float shrunk = std::min(1.0f, screen.width / std::max(toolbarWidth, 1.0f));
	Box& toolbar = places.toolbar;
	toolbar.width = toolbarWidth * shrunk;
	toolbar.height = BarSize::kToolbar * scale * shrunk;
	const float free = screen.width - toolbar.width, edge = std::min(gap, free);
	toolbar.left = tools.side == Side::Left ? edge : tools.side == Side::Right ? free - edge : free * 0.5f;
	const float outside = statusAt(tools.isTop) + gap;
	toolbar.top = tools.isTop ? outside : screen.height - outside - toolbar.height;

	// Under the headlines, which are at the edge without the toolbar.
	const float margin = tools.isTop ? gap : kUnderHeadlines * scale;
	// The map is in the corner, or beside the toolbar when that reaches the corner.
	const bool isMapLeft = layout.map.side == Side::Left;
	const bool isCornerFree = tools.isTop != layout.map.isTop || (isMapLeft ? toolbar.left >= mapColumn : toolbar.Right() <= screen.width - mapColumn);
	const float beside = isCornerFree ? statusAt(layout.map.isTop) : barsAt(layout.map.isTop);
	places.map = { isMapLeft ? gap : screen.width - gap - mapSize, layout.map.isTop ? beside + margin : screen.height - beside - gap - mapSize, mapSize, mapSize };

	// In the middle of the screen, so what the map takes at one side is missing at the other too.
	const float reserved = isMapOpen && layout.map.isTop == tools.isTop ? mapColumn : 0.0f;
	places.windows = { reserved, places.top + gap, screen.width - reserved, places.bottom - gap, Side::Middle, tools.isTop };
	if (!tools.isTop) places.windows.top = places.top;
	else places.windows.bottom = places.bottom;
	places.items = places.windows;
	places.items.side = tools.side;
	if (tools.side == Side::Left) { places.items.left = std::max(toolbar.left, isMapLeft ? reserved : 0.0f); places.items.right = screen.width - (isMapLeft ? 0.0f : reserved); }
	if (tools.side == Side::Right) { places.items.left = isMapLeft ? reserved : 0.0f; places.items.right = std::min(toolbar.Right(), screen.width - (isMapLeft ? 0.0f : reserved)); }
	if (tools.isTop) places.items.top = toolbar.Bottom() + gap;
	else places.items.bottom = toolbar.top - gap;

	const auto column = [&](Side side, bool isMapThere) {
		const bool meetsMap = isMapThere && layout.map.side == side;
		const float top = meetsMap && layout.map.isTop ? places.map.Bottom() + gap : places.top + margin;
		return Column{ side, std::max(top, places.top + margin), places.bottom - gap - (meetsMap && !layout.map.isTop ? mapColumn : 0.0f) }; };
	places.dataViews = column(layout.population == Side::Left ? Side::Right : Side::Left, isMapOpen);
	places.population = column(layout.population, true);   // the player can move it: it must not jump when the map opens
	return places;
}

int City::WayOutOfBars(const Span& whole, const Span& seen, int top, int bottom)
{
	const int room = bottom - top;
	if (whole.bottom > bottom && whole.bottom - whole.top <= room) return bottom - whole.bottom;
	if (top > 0 && seen.top < top && seen.bottom - seen.top <= room) return std::min(top - seen.top, std::max(bottom - seen.bottom, 0));
	return 0;
}
