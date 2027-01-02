// The toolbar: which buttons it has and what each one asks the game to do. No game headers here, so the tests can run it.
#pragma once
#include "city/CityTexts.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace City
{
	enum class ActionKind
	{
		None,
		Command,         // a command of the game's command server
		Button,          // the same as a click on this button of the original interface, which is hidden but still there
		Panel,           // the same, for a window that closes when the button is clicked again
		Original,        // show the original interface again
		Catalogue,       // open the window of the buildings; the id is a Catalogue::Category
		Place,           // start placing a building; the id is its lot
		Network,         // start the tool of a network; the id is that of its menu item
		Plant,           // the same for a plant
		Terrain,         // the same for a way to change the ground or for animals
		Disaster,        // the same for a disaster
		Direct,          // a button of a menu of the original that needs nothing of its menu
		Map,             // show or hide the small map
		Budget,          // show or hide the budget
		Graphs,          // the same for the graphs
		Polls,           // the same for the opinion polls
		DataViews,       // show or hide the list of the data views
		MySims,          // enter or leave the mode with the sims of the player
		News,            // show or hide the news of the game
		Settings,        // show or hide the settings of MOSAIC
		Region,          // a button of the original region view
		RegionSwitch,    // the same for one that can be on or off
	};

	// Buttons of the UI script 0xAA920991, whose state MOSAIC shows.
	namespace RegionButton
	{
		constexpr uint32_t kDelete = 0x2A5B0002;
		constexpr uint32_t kNames = 0xCA5CFEE2, kBoundaries = 0xEA5A96E6;
		constexpr uint32_t kSatellite = 0xABA290E1, kTransport = 0xCBA290EC;
	}

	struct Action
	{
		ActionKind kind = ActionKind::None;
		uint32_t id = 0;
	};

	struct Item
	{
		Text label;
		Action action;
		std::string_view icon = {};
		uint32_t colour = 0;   // 0xRRGGBB of a zone, instead of an icon
	};

	// A button of the toolbar. With items it opens them, without items it does its action.
	struct Tool
	{
		Text label;
		std::string_view icon;
		Action action;
		std::span<const Item> items;
		bool startsGroup = false;
	};

	// Before a city is founded only the god tools work, as in the original interface.
	std::span<const Tool> Toolbar(bool cityIsFounded);
	std::span<const Tool> RegionToolbar();
}
