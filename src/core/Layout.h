// Where the bars and the windows beside the city are. A theme can choose it (ThemeFile.h). No game and no ImGui here.
#pragma once
#include <string_view>

namespace Theme
{
	enum class Side { Left, Middle, Right };

	struct Corner
	{
		bool isTop = false;
		Side side = Side::Middle;
	};

	struct Layout
	{
		bool isStatusOnTop = false;              // the bar with the date and the funds
		Corner toolbar{ false, Side::Middle };
		Corner map{ false, Side::Right };
		Side population = Side::Left;            // the data views are at the other side
		bool isBottomFree = false;               // the taskbar of Windows may be over the lower edge. Not for themes
	};
	inline Layout layout;   // the one in use

	// Where the player wants the bars, whatever the theme says.
	enum class Edge { AsTheme, Top, Bottom };

	// The sides stay those of the theme. The map goes along: it would be under the taskbar too.
	constexpr Layout With(Layout places, Edge edge)
	{
		if (edge == Edge::AsTheme) return places;
		const bool isTop = edge == Edge::Top;
		places.isStatusOnTop = places.toolbar.isTop = places.map.isTop = places.isBottomFree = isTop;
		if (!isTop) places.map.side = Side::Right;   // the game opens windows at the lower left
		return places;
	}

	// For the file with the choices of the player.
	constexpr std::string_view Written(Edge edge) { return edge == Edge::Top ? "top" : edge == Edge::Bottom ? "bottom" : "theme"; }
	constexpr Edge ParseEdge(std::string_view text)
	{
		for (const Edge edge : { Edge::Top, Edge::Bottom }) if (text == Written(edge)) return edge;
		return Edge::AsTheme;
	}
}
