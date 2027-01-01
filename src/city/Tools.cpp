// Command IDs: the table of names and IDs at 0x00B0DD98 of SimCity 4.exe 1.1.641 (ToggleGodPanel, ZoneLowResidentialTool...).
// The one-way road, the ground highway and the monorail are only in the table at 0x00B09038.
// Button IDs: the UI scripts 0x2BC90671 (toolbar and dashboard) and 0xAA53E3EA, 0x69E3D347 (god tools) of SimCity_1.dat;
// the game handles all of them in one function, 0x007F4690.

#include "city/Tools.h"
#include "catalogue/CatalogueModel.h"

namespace
{
	using namespace City;

	constexpr Action Command(uint32_t id) { return { ActionKind::Command, id }; }
	constexpr Action Button(uint32_t id) { return { ActionKind::Button, id }; }
	constexpr Action Menu(uint32_t id) { return { ActionKind::Menu, id }; }
	constexpr Action Panel(uint32_t id) { return { ActionKind::Panel, id }; }
	constexpr Action Buildings(Catalogue::Category category) { return { ActionKind::Catalogue, static_cast<uint32_t>(category) }; }

	constexpr uint32_t kLowResidential = 0x8FD97F, kMediumResidential = 0x4CB944, kHighResidential = 0x1F7A2C;
	constexpr uint32_t kLowCommercial = 0x8FB8F0, kMediumCommercial = 0x4C8CE0, kHighCommercial = 0x2458A8;
	constexpr uint32_t kAgricultural = 0xF0E088, kMediumIndustrial = 0xE0B030, kHighIndustrial = 0xA87818;
	constexpr uint32_t kLandfill = 0x8A6A4A;

	constexpr Item kZones[] = {
		{ Text::ResidentialLow, Command(0x6A935CF7), kLowResidential },
		{ Text::ResidentialMedium, Command(0x6A935D0B), kMediumResidential },
		{ Text::ResidentialHigh, Command(0x6A935D0E), kHighResidential },
		{ Text::CommercialLow, Command(0x6A935D11), kLowCommercial },
		{ Text::CommercialMedium, Command(0x6A935D17), kMediumCommercial },
		{ Text::CommercialHigh, Command(0x6A935D1A), kHighCommercial },
		{ Text::Agricultural, Command(0x6A935D1D), kAgricultural },
		{ Text::IndustrialMedium, Command(0x6A935D25), kMediumIndustrial },
		{ Text::IndustrialHigh, Command(0x6A935D2B), kHighIndustrial },
		{ Text::Landfill, Command(0x6A935D28), kLandfill },
		{ Text::Dezone, Command(0x6A935D2E) },
	};
	constexpr Item kRoads[] = {
		{ Text::Street, Command(0x6A935DC2) },
		{ Text::Road, Command(0x6A935DC0) },
		{ Text::OneWayRoad, Command(0x4BE098F7) },
		{ Text::Avenue, Command(0x6B730F78) },
		{ Text::GroundHighway, Command(0x4BE098FD) },
		{ Text::ElevatedHighway, Command(0x6A935DC5) },
		{ Text::MoreBuildings, Menu(0xA994824D) },
	};
	constexpr Item kTransit[] = {
		{ Text::Rail, Command(0x6A935DDA) },
		{ Text::ElevatedRail, Command(0x2B79E72B) },
		{ Text::Monorail, Command(0x8BE098F4) },
		{ Text::Subway, Command(0x6A935DE3) },
		{ Text::BusStop, Command(0x6A935DC9) },
		{ Text::SubwayStation, Command(0x6A935DE6) },
		{ Text::PassengerStation, Command(0x6A935DDD) },
		{ Text::FreightStation, Command(0x6A935DDF) },
		{ Text::ElevatedRailStation, Command(0x2BFE11C9) },
		{ Text::FerryTerminal, Command(0x2BFE1095) },
		{ Text::Stations, Buildings(Catalogue::Category::Transit) },
		{ Text::Airports, Buildings(Catalogue::Category::Airports) },
		{ Text::Seaports, Buildings(Catalogue::Category::Seaports) },
		{ Text::MoreBuildings, Menu(0xA994824D) },
	};
	constexpr Item kUtilities[] = {
		{ Text::PowerLines, Command(0x6A935DEB) },
		{ Text::WaterPipes, Command(0x6A935DEE) },
		{ Text::PowerPlants, Buildings(Catalogue::Category::Power) },
		{ Text::WaterBuildings, Buildings(Catalogue::Category::Water) },
		{ Text::WasteBuildings, Buildings(Catalogue::Category::Waste) },
		{ Text::MoreBuildings, Menu(0xE991EE2F) },
	};
	constexpr Item kPolice[] = {
		{ Text::PoliceKiosk, Command(0x2BFE0BEA) },
		{ Text::PoliceSmall, Command(0x6A935DF1) },
		{ Text::PoliceLarge, Command(0x6A935DF4) },
		{ Text::Jail, Command(0x6A935DF7) },
		{ Text::MoreBuildings, Buildings(Catalogue::Category::Police) },
	};
	constexpr Item kFire[] = {
		{ Text::FireSmall, Command(0x6A935DFA) },
		{ Text::FireLarge, Command(0x6A935DFD) },
		{ Text::MoreBuildings, Buildings(Catalogue::Category::Fire) },
	};
	constexpr Item kHealth[] = {
		{ Text::Clinic, Command(0x6A935E0A) },
		{ Text::Hospital, Command(0x6A935E0D) },
		{ Text::MoreBuildings, Buildings(Catalogue::Category::Health) },
	};
	constexpr Item kEducation[] = {
		{ Text::ElementarySchool, Command(0x6A935E14) },
		{ Text::HighSchool, Command(0x6A935E11) },
		{ Text::College, Command(0x6A935E17) },
		{ Text::MoreBuildings, Buildings(Catalogue::Category::Education) },
	};
	constexpr Item kGod[] = {
		{ Text::Disasters, Menu(0x69B9324A) },
		{ Text::DayAndNight, Command(0x6A935E27) },
		{ Text::DayOnly, Command(0x6A935E1E) },
		{ Text::NightOnly, Command(0x6A935E21) },
		{ Text::ReconcileEdges, Button(0x4A551A6B) },
		{ Text::ObliterateCity, Command(0x2A94A5B6) },
	};
	// The game refuses to obliterate a city that is not founded (0x007F1EDB).
	constexpr Item kNewCityGod[] = {
		{ Text::Disasters, Menu(0x69B9324A) },
		{ Text::DayAndNight, Command(0x6A935E27) },
		{ Text::DayOnly, Command(0x6A935E1E) },
		{ Text::NightOnly, Command(0x6A935E21) },
		{ Text::ReconcileEdges, Button(0x4A551A6B) },
	};
	constexpr Item kCamera[] = {
		{ Text::ZoomIn, Command(0x6A935CB7) },
		{ Text::ZoomOut, Command(0x6A935CBA) },
		{ Text::RotateLeft, Command(0x6A935CCC) },
		{ Text::RotateRight, Command(0x6A935CC9) },
		{ Text::Grid, Command(0x6A935CE8) },
		{ Text::SignsAndLabels, Command(0x6B98058A) },
	};
	constexpr Item kMenu[] = {
		{ Text::SaveCity, Command(0x6A935E36) },
		{ Text::ExitToRegion, Command(0x6A935E39) },
		{ Text::QuitGame, Command(0x6A935E3C) },
		{ Text::GraphicOptions, Command(0x6A935E2D) },
		{ Text::AudioOptions, Command(0x6A935E34) },
		{ Text::PlayOptions, Command(0x6A935E2A) },
		{ Text::PhotoAlbum, Command(0x6A935E45) },
		{ Text::Snapshot, Command(0x6A935E4B) },
		{ Text::OriginalInterface, { ActionKind::Original, 0 } },
	};

	constexpr Tool kCityToolbar[] = {
		{ Text::Bulldoze, "bulldoze", Command(0x6A935D36), {} },
		{ Text::Query, "query", Command(0x6A935CF3), {} },
		{ Text::RouteQuery, "routequery", Command(0x6A935CF4), {} },
		{ Text::Zones, "zones", {}, kZones, true },
		{ Text::Roads, "roads", {}, kRoads },
		{ Text::Transit, "transit", {}, kTransit },
		{ Text::Utilities, "utilities", {}, kUtilities },
		{ Text::Police, "police", {}, kPolice },
		{ Text::Fire, "fire", {}, kFire },
		{ Text::Health, "health", {}, kHealth },
		{ Text::Education, "education", {}, kEducation },
		{ Text::Civic, "civic", Buildings(Catalogue::Category::All), {} },
		{ Text::Landscape, "landscape", Button(0x8991EE08), {} },
		{ Text::Emergency, "emergency", Button(0x6991EE42), {} },
		{ Text::God, "god", {}, kGod },
		{ Text::Advisors, "advisors", Panel(0x49EDF9B7), {}, true },
		{ Text::Budget, "budget", Panel(0x00000041), {} },
		{ Text::DataViews, "dataviews", Panel(0x99887755), {} },
		{ Text::Graphs, "graphs", Panel(0x15200002), {} },
		{ Text::Polls, "polls", Panel(0x15200003), {} },
		{ Text::BuildingStyles, "buildingstyles", Panel(0xABC54125), {} },
		{ Text::News, "news", { ActionKind::News, 0 }, {} },
		{ Text::Map, "map", { ActionKind::Map, 0 }, {}, true },
		{ Text::Camera, "camera", {}, kCamera },
		{ Text::Menu, "menu", {}, kMenu },
	};

	constexpr Tool kNewCityToolbar[] = {
		{ Text::Terraform, "terraform", Button(0x49E95D2B), {} },
		{ Text::TerrainEffects, "terraineffects", Button(0x8A32DDDB), {} },
		{ Text::God, "god", {}, kNewCityGod },
		{ Text::FoundCity, "foundcity", Command(0x6A935CA4), {}, true },
		{ Text::Map, "map", { ActionKind::Map, 0 }, {}, true },
		{ Text::Camera, "camera", {}, kCamera },
		{ Text::Menu, "menu", {}, kMenu },
	};
}

std::span<const Tool> City::Toolbar(bool cityIsFounded)
{
	if (cityIsFounded) return kCityToolbar;
	return kNewCityToolbar;
}

Texts City::EnglishTexts()
{
	return {
#define CITY_TEXT(name, instance, english) english,
#include "city/CityTexts.def"
#undef CITY_TEXT
	};
}
