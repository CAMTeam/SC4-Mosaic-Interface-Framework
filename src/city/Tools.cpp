// Command IDs: the table of names and IDs at 0x00B0DD98 of SimCity 4.exe 1.1.641 (ToggleGodPanel, ZoneLowResidentialTool...).
// Only the 132 commands of the list at 0x00ABC070 reach the view of the city: the tools for the helicopter and the fire plane
// have a name (0x00B09038), but are not in that list, so the buttons are used for them.
// Button IDs: the UI scripts 0x2BC90671 (toolbar and dashboard) and 0xAA53E3EA, 0x69E3D347 (god tools) of SimCity_1.dat;
// the game handles all of them in one function, 0x007F4690. Direct: the buttons of the
// scripts 0x09923283, 0xE9923283, 0xAAA44448 and 0x899302FC that do their work without a menu (0x007ED720, 0x007E7130).

#include "city/Tools.h"
#include "catalogue/CatalogueModel.h"

namespace
{
	using namespace City;

	constexpr Action Command(uint32_t id) { return { ActionKind::Command, id }; }
	constexpr Action Button(uint32_t id) { return { ActionKind::Button, id }; }
	constexpr Action Direct(uint32_t id) { return { ActionKind::Direct, id }; }
	constexpr Action Panel(uint32_t id) { return { ActionKind::Panel, id }; }
	constexpr Action Buildings(Catalogue::Category category) { return { ActionKind::Catalogue, static_cast<uint32_t>(category) }; }

	constexpr uint32_t kLowResidential = 0x8FD97F, kMediumResidential = 0x4CB944, kHighResidential = 0x1F7A2C;
	constexpr uint32_t kLowCommercial = 0x8FB8F0, kMediumCommercial = 0x4C8CE0, kHighCommercial = 0x2458A8;
	constexpr uint32_t kAgricultural = 0xF0E088, kMediumIndustrial = 0xE0B030, kHighIndustrial = 0xA87818;
	constexpr uint32_t kLandfill = 0x8A6A4A;

	constexpr Item kZones[] = {
		{ Text::ResidentialLow, Command(0x6A935CF7), {}, kLowResidential },
		{ Text::ResidentialMedium, Command(0x6A935D0B), {}, kMediumResidential },
		{ Text::ResidentialHigh, Command(0x6A935D0E), {}, kHighResidential },
		{ Text::CommercialLow, Command(0x6A935D11), {}, kLowCommercial },
		{ Text::CommercialMedium, Command(0x6A935D17), {}, kMediumCommercial },
		{ Text::CommercialHigh, Command(0x6A935D1A), {}, kHighCommercial },
		{ Text::Agricultural, Command(0x6A935D1D), {}, kAgricultural },
		{ Text::IndustrialMedium, Command(0x6A935D25), {}, kMediumIndustrial },
		{ Text::IndustrialHigh, Command(0x6A935D2B), {}, kHighIndustrial },
		{ Text::Landfill, Command(0x6A935D28), {}, kLandfill },
		{ Text::Dezone, Command(0x6A935D2E), "dezone" },
	};
	constexpr Item kLandscape[] = {
		{ Text::Plants, Buildings(Catalogue::Category::Plants), "plants" },
		{ Text::Parks, Buildings(Catalogue::Category::Parks), "landscape" },
		{ Text::RaiseTerrain, Direct(0xEA32DDBB), "raise" },
		{ Text::LowerTerrain, Direct(0x4A32DDC7), "lower" },
		{ Text::LevelTerrain, Direct(0xEA32DDE5), "level" },
		{ Text::PlaceSign, Command(0x0B980581), "sign" },
		{ Text::PlaceLabel, Command(0x0B980587), "labels" },
		{ Text::RemoveSigns, Command(0xABCDEE11), "removesign" },
	};
	constexpr Item kEmergency[] = {
		{ Text::PoliceCar, Command(0xCA935DBD), "policecar" },
		{ Text::PoliceHelicopter, Direct(0x4BFC8C2F), "helicopter" },
		{ Text::FireEngine, Command(0x6A935D39), "fireengine" },
		{ Text::FirePlane, Direct(0x6BFC8C55), "fireplane" },
		{ Text::GoToDisaster, Direct(0x0992FD36), "goto" },
	};
	constexpr Item kTerraform[] = {
		{ Text::Mountains, Buildings(Catalogue::Category::Mountains), "raise" },
		{ Text::Valleys, Buildings(Catalogue::Category::Valleys), "valley" },
		{ Text::LevelTerrain, Buildings(Catalogue::Category::Level), "level" },
		{ Text::SeedForest, Direct(0x899231E6), "plants" },
		{ Text::Animals, Buildings(Catalogue::Category::Animals), "animals" },
	};
	constexpr Item kTerrainEffects[] = {
		{ Text::Erode, Direct(0x0AA44502), "erode" },
		{ Text::Smooth, Direct(0x0AA44503), "smooth" },
		{ Text::RaiseAll, Direct(0x0AA44504), "raise" },
		{ Text::LowerAll, Direct(0x0AA44505), "lower" },
	};
	constexpr Item kGod[] = {
		{ Text::Disasters, Buildings(Catalogue::Category::Disasters), "disasters" },
		{ Text::DayAndNight, Command(0x6A935E27), "dayandnight" },
		{ Text::DayOnly, Command(0x6A935E1E), "day" },
		{ Text::NightOnly, Command(0x6A935E21), "night" },
		{ Text::ReconcileEdges, Button(0x4A551A6B), "edges" },
		{ Text::ObliterateCity, Command(0x2A94A5B6), "obliterate" },
	};
	// The game refuses to obliterate a city that is not founded (0x007F1EDB).
	constexpr Item kNewCityGod[] = {
		{ Text::Disasters, Buildings(Catalogue::Category::Disasters), "disasters" },
		{ Text::DayAndNight, Command(0x6A935E27), "dayandnight" },
		{ Text::DayOnly, Command(0x6A935E1E), "day" },
		{ Text::NightOnly, Command(0x6A935E21), "night" },
		{ Text::ReconcileEdges, Button(0x4A551A6B), "edges" },
	};
	constexpr Item kCamera[] = {
		{ Text::ZoomIn, Command(0x6A935CB7), "zoomin" },
		{ Text::ZoomOut, Command(0x6A935CBA), "zoomout" },
		{ Text::RotateLeft, Command(0x6A935CCC), "rotateleft" },
		{ Text::RotateRight, Command(0x6A935CC9), "rotateright" },
		{ Text::Grid, Command(0x6A935CE8), "grid" },
		{ Text::SignsAndLabels, Command(0x6B98058A), "labels" },
	};
	constexpr Item kMenu[] = {
		{ Text::SaveCity, Command(0x6A935E36), "save" },
		{ Text::ExitToRegion, Command(0x6A935E39), "region" },
		{ Text::QuitGame, Command(0x6A935E3C), "quit" },
		{ Text::GraphicOptions, Command(0x6A935E2D), "screen" },
		{ Text::AudioOptions, Command(0x6A935E34), "sound" },
		{ Text::PlayOptions, Command(0x6A935E2A), "options" },
		{ Text::MosaicSettings, { ActionKind::Settings, 0 }, "themes" },
		{ Text::PhotoAlbum, Command(0x6A935E45), "album" },
		{ Text::Snapshot, Command(0x6A935E4B), "snapshot" },
		{ Text::OriginalInterface, { ActionKind::Original, 0 }, "original" },
	};

	constexpr Tool kCityToolbar[] = {
		{ Text::Bulldoze, "bulldoze", Command(0x6A935D36), {} },
		{ Text::Query, "query", Command(0x6A935CF3), {} },
		{ Text::RouteQuery, "routequery", Command(0x6A935CF4), {} },
		{ Text::Zones, "zones", {}, kZones, true },
		{ Text::Roads, "roads", Buildings(Catalogue::Category::Roads), {} },
		{ Text::Transit, "transit", Buildings(Catalogue::Category::Rail), {} },
		{ Text::Utilities, "utilities", Buildings(Catalogue::Category::Power), {} },
		{ Text::Police, "police", Buildings(Catalogue::Category::Police), {} },
		{ Text::Fire, "fire", Buildings(Catalogue::Category::Fire), {} },
		{ Text::Health, "health", Buildings(Catalogue::Category::Health), {} },
		{ Text::Education, "education", Buildings(Catalogue::Category::Education), {} },
		{ Text::Civic, "civic", Buildings(Catalogue::Category::All), {} },
		{ Text::Landscape, "landscape", {}, kLandscape },
		{ Text::Emergency, "emergency", {}, kEmergency },
		{ Text::God, "god", {}, kGod },
		{ Text::Advisors, "advisors", Panel(0x49EDF9B7), {}, true },
		{ Text::Budget, "budget", { ActionKind::Budget, 0 }, {} },
		{ Text::DataViews, "dataviews", { ActionKind::DataViews, 0 }, {} },
		{ Text::Graphs, "graphs", { ActionKind::Graphs, 0 }, {} },
		{ Text::Polls, "polls", { ActionKind::Polls, 0 }, {} },
		{ Text::BuildingStyles, "buildingstyles", Panel(0xABC54125), {} },
		{ Text::News, "news", { ActionKind::News, 0 }, {} },
		{ Text::MySims, "mysims", { ActionKind::MySims, 0 }, {} },
		{ Text::Map, "map", { ActionKind::Map, 0 }, {}, true },
		{ Text::Camera, "camera", {}, kCamera },
		{ Text::Menu, "menu", {}, kMenu },
	};

	constexpr Tool kNewCityToolbar[] = {
		{ Text::Terraform, "terraform", {}, kTerraform },
		{ Text::TerrainEffects, "terraineffects", {}, kTerrainEffects },
		{ Text::God, "god", {}, kNewCityGod },
		{ Text::FoundCity, "foundcity", Command(0x6A935CA4), {}, true },
		{ Text::Map, "map", { ActionKind::Map, 0 }, {}, true },
		{ Text::Camera, "camera", {}, kCamera },
		{ Text::Menu, "menu", {}, kMenu },
	};

	constexpr Item kRegionMenu[] = {
		{ Text::GraphicOptions, { ActionKind::Region, 0x098F4F6C }, "screen" },
		{ Text::AudioOptions, { ActionKind::Region, 0xA98F4F88 }, "sound" },
		{ Text::PlayOptions, { ActionKind::Region, 0x0A5510A9 }, "options" },
		{ Text::OriginalInterface, { ActionKind::Original, 0 }, "original" },
		{ Text::QuitGame, { ActionKind::Region, 0x26C10A3E }, "quit" },
	};
	constexpr Tool kRegionToolbar[] = {
		{ Text::NewRegion, "newregion", { ActionKind::Region, 0x2A5B0000 }, {} },
		{ Text::LoadRegion, "region", { ActionKind::Region, 0x2A5B0001 }, {} },
		{ Text::DeleteRegion, "deleteregion", { ActionKind::Region, RegionButton::kDelete }, {} },
		{ Text::CityNames, "labels", { ActionKind::RegionSwitch, RegionButton::kNames }, {}, true },
		{ Text::CityBoundaries, "boundaries", { ActionKind::RegionSwitch, RegionButton::kBoundaries }, {} },
		{ Text::SatelliteView, "satellite", { ActionKind::Region, RegionButton::kSatellite }, {}, true },
		{ Text::TransportMap, "routequery", { ActionKind::Region, RegionButton::kTransport }, {} },
		{ Text::Snapshot, "snapshot", { ActionKind::Region, 0x8A1DA655 }, {}, true },
		{ Text::PhotoAlbum, "album", { ActionKind::Region, 0xCA1DA670 }, {} },
		{ Text::MosaicSettings, "themes", { ActionKind::Settings, 0 }, {}, true },
		{ Text::Menu, "menu", {}, kRegionMenu },
	};
}

std::span<const Tool> City::Toolbar(bool cityIsFounded)
{
	if (cityIsFounded) return kCityToolbar;
	return kNewCityToolbar;
}

std::span<const Tool> City::RegionToolbar() { return kRegionToolbar; }

Texts City::EnglishTexts()
{
	return {
#define CITY_TEXT(name, instance, english) english,
#include "city/CityTexts.def"
#undef CITY_TEXT
	};
}
