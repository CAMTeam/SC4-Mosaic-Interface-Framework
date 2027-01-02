// Draws the windows of MOSAIC into a picture without the game, to look at a change before trying it in SimCity 4.
// Usage: preview <font.ttf> <scale> <out.ppm> <population|button|city|items|newcity|buildings|nothing|submenus|submenu|terrain|map|taxes|departments|ordinances|loans|neighbours|year|query|queryheader|queryown|question|list|polls|graph|bars|dataviews|layout|layoutwindow|settings|region|regionempty> [theme.txt [folder with icons]]
// Build: see the "windows" job of .github/workflows/tests.yml.

#include "budget/BudgetPanel.h"
#include "catalogue/CataloguePanel.h"
#include "city/CityBar.h"
#include "core/ThemeFile.h"
#include "dataviews/DataViewPanel.h"
#include "dialogs/DialogPanel.h"
#include "map/MapPanel.h"
#include "population/PopulationPanel.h"
#include "region/RegionPanel.h"
#include "statistics/StatisticsPanel.h"
#include "themes/ThemePanel.h"

#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace
{
	struct Picture
	{
		int width;
		int height;
		std::vector<float> rgb;
	};

	struct Texture
	{
		const unsigned char* rgba;
		int width;
		int height;
	};

	ImTextureID IdOf(const Texture& texture) { return (ImTextureID)(intptr_t)&texture; }

	float Edge(const ImVec2& a, const ImVec2& b, float x, float y) { return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x); }

	void Triangle(Picture& picture, const ImDrawVert* v[3], const ImVec4& clip, const Texture& texture)
	{
		const float area = Edge(v[0]->pos, v[1]->pos, v[2]->pos.x, v[2]->pos.y);
		if (std::fabs(area) < 1e-6f) return;
		const float x0 = std::max({ clip.x, 0.0f, std::floor(std::min({ v[0]->pos.x, v[1]->pos.x, v[2]->pos.x })) });
		const float y0 = std::max({ clip.y, 0.0f, std::floor(std::min({ v[0]->pos.y, v[1]->pos.y, v[2]->pos.y })) });
		const float x1 = std::min({ clip.z, float(picture.width), std::ceil(std::max({ v[0]->pos.x, v[1]->pos.x, v[2]->pos.x })) });
		const float y1 = std::min({ clip.w, float(picture.height), std::ceil(std::max({ v[0]->pos.y, v[1]->pos.y, v[2]->pos.y })) });
		for (int y = int(y0); y < int(y1); ++y)
			for (int x = int(x0); x < int(x1); ++x)
			{
				const float px = float(x) + 0.5f, py = float(y) + 0.5f;
				float w[3] = { Edge(v[1]->pos, v[2]->pos, px, py) / area, Edge(v[2]->pos, v[0]->pos, px, py) / area, 0.0f };
				w[2] = 1.0f - w[0] - w[1];
				// Pixels on an edge shared by two triangles belong to one of them only.
				bool inside = true;
				for (int k = 0; k < 3; ++k)
				{
					const ImVec2 a = v[(k + 1) % 3]->pos, b = v[(k + 2) % 3]->pos;
					const bool owns = area > 0 ? (b.y < a.y || (b.y == a.y && b.x > a.x)) : (b.y > a.y || (b.y == a.y && b.x < a.x));
					if (w[k] < 0.0f || (w[k] == 0.0f && !owns)) inside = false;
				}
				if (!inside) continue;
				float colour[4]{}, u = 0.0f, t = 0.0f;
				for (int k = 0; k < 3; ++k)
				{
					for (int c = 0; c < 4; ++c) colour[c] += w[k] * float((v[k]->col >> (8 * c)) & 255) / 255.0f;
					u += w[k] * v[k]->uv.x;
					t += w[k] * v[k]->uv.y;
				}
				const int tx = std::clamp(int(u * float(texture.width)), 0, texture.width - 1), ty = std::clamp(int(t * float(texture.height)), 0, texture.height - 1);
				const unsigned char* const texel = &texture.rgba[(ty * texture.width + tx) * 4];
				for (int c = 0; c < 4; ++c) colour[c] *= float(texel[c]) / 255.0f;
				const float alpha = colour[3];
				float* const out = &picture.rgb[std::size_t(y * picture.width + x) * 3];
				for (int c = 0; c < 3; ++c) out[c] = out[c] * (1.0f - alpha) + colour[c] * alpha;
			}
	}

	Population::Data ExampleCity()
	{
		Population::Data data;
		data.population = 70462;
		data.populationMonthAgo = 72983;
		data.residents = { 41210, 23790, 5462 };
		data.commercialJobs = 21000;
		data.industrialJobs = 18898;
		data.educationQuotient = 96.0f;
		data.healthQuotient = 88.0f;
		data.lifeExpectancy = 72.0f;
		data.ages = { 7200.f, 6100.f, 11800.f, 12400.f, 10900.f, 8900.f, 6900.f, 4300.f, 1962.f };
		return data;
	}

	City::StatusData ExampleStatus(bool founded)
	{
		City::StatusData data;
		data.cityName = "Cupertino";
		data.date = "30 Dec 2026";
		data.founded = founded;
		data.speed = City::Speed::Medium;
		data.funds = 1284530;
		data.monthlyBalance = 2417;
		data.population = 70462;
		data.mayorRating = 46;
		data.demands = { City::Demand{ 3200.0f, 6000.0f, -6000.0f }, City::Demand{ -900.0f, 9000.0f, -9000.0f }, City::Demand{ 5100.0f, 6000.0f, -6000.0f } };
		return data;
	}

	Catalogue::Content ExampleContent()
	{
		using Catalogue::Availability;
		namespace MenuId = Catalogue::MenuId;
		struct Example { const char* name; uint32_t menu, cost; Availability availability; };
		constexpr uint32_t passenger = 0x35380C75, freight = 0x3557F0A1, yards = 0x39BA25C7;
		const Example examples[] = {
			{ "Small Police Station", MenuId::kPolice, 150, Availability::Available }, { "Fire Station", MenuId::kFire, 400, Availability::Available },
			{ "Passenger Station", passenger, 250, Availability::Available }, { "Freight Station", freight, 300, Availability::Available },
			{ "Railyard", yards, 90, Availability::Available },
			{ "High School with a name that is much too long for its card, as plugins like to have", MenuId::kEducation, 300, Availability::Available },
			{ "University", MenuId::kReward, 15000, Availability::NotYet }, { "Mayor's House", MenuId::kReward, 0, Availability::AlreadyBuilt },
			{ "Coal Power Plant", MenuId::kPower, 9500, Availability::Available }, { "Small Park", MenuId::kPark, 40, Availability::Available } };
		Catalogue::Content content;
		content.submenus.Add({ passenger, MenuId::kRail, 0, 1, "Passenger Rail", "" });
		content.submenus.Add({ freight, MenuId::kRail, 0, 2, "Freight Rail Stations", "" });
		content.submenus.Add({ yards, MenuId::kRail, 0, 3, "Yards", "" });
		for (uint32_t copy = 0; copy < 4; ++copy)
			for (const Example& example : examples)
			{
				Catalogue::Item item;
				item.id = 1;
				item.name = example.name;
				item.cost = example.cost;
				item.order = static_cast<int32_t>(copy) + 10;
				item.menus = { example.menu };
				item.availability = example.availability;
				content.items.push_back(item);
			}
		for (const char* const name : { "Railroad", "Monorail", "Elevated Rail" })
		{
			Catalogue::Item item;
			item.use = Catalogue::Use::Network;
			item.name = name;
			item.menus = { MenuId::kRail };
			content.items.push_back(item);
		}
		for (const char* const name : { "Cliff", "Mountain", "Steep hills" })
		{
			Catalogue::Item item;
			item.use = Catalogue::Use::Terrain;
			item.name = name;
			item.menus = { MenuId::kMountains };
			content.items.push_back(item);
		}
		for (Catalogue::Item& item : content.items) Catalogue::Prepare(item);
		return content;
	}

	// A river, some hills, zones and roads.
	const Map::Picture& ExampleMap()
	{
		static const Map::Picture picture = [] {
			Map::Picture made;
			made.Reset(128, 128);
			made.Advance(128 * 128, [](uint32_t x, uint32_t z) {
				Map::Cell cell;
				const float fx = float(x), fz = float(z);
				cell.height = 120.0f + 110.0f * std::sin(fx * 0.06f) * std::cos(fz * 0.05f);
				cell.slope = 6.0f * std::cos(fx * 0.3f + fz * 0.2f);
				if (std::fabs(fx - 40.0f - 14.0f * std::sin(fz * 0.05f)) < 6.0f) cell.waterDepth = 12.0f;
				if (x > 64 && x < 110 && z > 30 && z < 90) cell.zone = 1 + int((x / 8 + z / 10) % 9);
				cell.network = cell.zone > 0 && (x % 8 == 0 || z % 10 == 0);
				return cell;
			});
			return made;
		}();
		return picture;
	}

	Budget::Data ExampleBudget()
	{
		Budget::Data data;
		data.funds = 998541489;
		data.income = 21387;
		data.expenses = 29000;
		data.year = { 250300, 341200, 207500, 283200 };
		for (std::size_t n = 0; n < Budget::kTaxes; ++n) data.taxes[n] = { 7.0f + 0.5f * float(n % 5), int64_t(n * 412) };
		const auto department = [](uint32_t id, uint32_t group, const char* name, int64_t expenses, int64_t income, float funding, bool canChange, std::vector<Budget::Line> lines) {
			Budget::Department result;
			result.id = id;
			result.group = group;
			result.name = name;
			result.expenses = expenses;
			result.income = income;
			result.funding = funding;
			result.canChange = canChange;
			result.lines = std::move(lines);
			return result; };
		data.groups = { { 1, "Health & Education" }, { 2, "Business Deals" }, { 3, "Nothing to show" } };
		data.departments = {
			department(1, 1, "Health", 2040, 0, 1.0f, true, { { 200, "Clinic", -1020, 1 }, { 201, "Large Medical Center", -1020, 1 } }),
			department(2, 1, "Education", 3433, 0, 0.85f, true, { { 210, "Local Branch Library", -250, 1 }, { 211, "Elementary School", -153, 12 } }),
			department(3, 1, "School Buses", 58, 0, 1.2f, true, {}),
			department(4, 2, "A department of a plugin with a very long name", 100, 1250, 1.0f, false,
				{ { 300, "Visitors of a theme park with a very long name that does not fit here", 1250, 2 }, { 301, "Maintenance", -100, {} } }) };
		data.departments[0].hasBuildings = data.departments[1].hasBuildings = true;
		data.departments[0].buildings = { { 1, 1, "Clinic", "340 / 500", 1020, 1.0f }, { 2, 1, "Large Medical Center of the old town", "1800 / 1500", 1020, 0.7f } };
		data.ordinances = { { 1, "Free Clinics", "More health for everybody.", -250, -500, true }, { 2, "Legalize Gambling", "", 300, 0, false, true },
			{ 3, "Smoke Detectors", "", -60, 0, true } };
		data.loans = { { 50000, 550, 75 }, { 10000, 110, 118 } };
		data.borrowed = 41050;
		data.borrowingLimit = 300000;
		data.loanStep = 5000;
		data.highestLoan = 100000;
		data.mostLoans = 20;
		data.offer = { 5000, 55, 6600, 120 };
		const std::vector<int64_t> incomes = { 110, 205, 290 }, costs = { -140, -290, -460 };
		data.deals = { { Budget::kBuyWater, 1, "Porto Nuovo", 2000, -290, 1000, costs, true, false },
			{ Budget::kSendGarbage, 2, "A city with a very long name by the sea", 0, 0, 1000, costs, false, false },
			{ Budget::kSellPower, 1, "Porto Nuovo", 24000, 1940, 1000, incomes, true, true },
			{ Budget::kSellPower, 2, "San Marco", 0, 0, 1000, incomes, false, false } };
		data.hasDeals = true;
		return data;
	}

	// A made-up window with every kind of control.
	Dialogs::Dialog ExampleQuery()
	{
		using namespace Dialogs;
		Dialog dialog;
		dialog.id = 1;
		dialog.place = { 814, 100, 1106, 384 };
		uint64_t id = 10;
		const auto add = [&](Kind kind, Area area, const char* text, Align align = Align::Left, uint32_t colour = 0x3F4967) -> Control& {
			Control control;
			control.kind = kind;
			control.id = id++;
			control.area = area;
			control.text = text;
			control.align = align;
			control.colour = colour;
			dialog.controls.push_back(control);
			return dialog.controls.back(); };
		const auto row = [&](int32_t top, const char* name, const char* value, uint32_t colour = 0x001054) {
			add(Kind::Text, { 12, top, 187, top + 18 }, name);
			add(Kind::Text, { 196, top, 278, top + 18 }, value, Align::Right, colour); };
		add(Kind::Edit, { 13, 10, 279, 34 }, "Old Town Station").longest = 128;
		add(Kind::Text, { 12, 46, 145, 66 }, "Effectiveness");
		add(Kind::Picture, { 147, 46, 267, 68 }, "");
		row(69, "Arrests", "38");
		// Two texts that are buttons, as in the windows of some plugins.
		add(Kind::Button, { 12, 212, 150, 230 }, "Max. fire stage").isLabel = true;
		add(Kind::Button, { 150, 212, 278, 230 }, "4 / 40", Align::Right).isLabel = true;
		row(87, "A name that is much longer than its place", "1,204");
		row(105, "Local funding", "95%");
		row(149, "Cars", "4");
		row(167, "Monthly cost", "\xC2\xA7""1,250", 0x770000);
		Control& slider = add(Kind::Slider, { 90, 128, 210, 146 }, "");
		slider.highest = 120;
		slider.value = 95;
		add(Kind::Check, { 12, 190, 187, 208 }, "Show the area").isOn = true;
		add(Kind::Button, { 131, 244, 281, 274 }, "Close");
		return dialog;
	}

	// The buttons with an icon of MOSAIC: the advisors, and two beside a title.
	Dialogs::Dialog ExampleAdvisors()
	{
		using namespace Dialogs;
		Dialog dialog;
		dialog.id = 7;
		dialog.isModal = false;
		dialog.place = { 480, 60, 1054, 190 };
		const auto add = [&](Kind kind, Area area, uint32_t button) {
			Control control;
			control.kind = kind;
			control.id = dialog.controls.size() + 1;
			control.area = area;
			control.icon = IconOf(button, 0);
			dialog.controls.push_back(control); };
		add(Kind::Text, { 12, 5, 380, 29 }, 0);
		dialog.controls[0].text = "Advisors";
		int32_t left = 51;
		for (const uint32_t button : { 0xCA15C7CFu, 0x2A15C7F1u, 0x6A15C7AAu, 0x8A15C802u, 0x6A15C7BEu, 0xAA15C7E2u, 0xAA15C795u })
		{
			add(Kind::Canvas, { left + 2, 30, left + 50, 82 }, 0);
			dialog.controls.back().isLive = true;
			dialog.controls.back().takesMouse = false;
			add(Kind::Button, { left, 29, left + 55, 123 }, button);
			left += 70;
		}
		left = 400;
		for (const uint32_t button : { 0x2A1D973Eu, 0xAA1D969Du, 0xAA1D9734u, 0xCA19DD28u, 0x4A231510u })
		{
			add(Kind::Button, { left, 5, left + 22, 25 }, button);
			left += 30;
		}
		return dialog;
	}

	// The window that founds a city, with the places of its UI script.
	Dialogs::Dialog ExampleFounding()
	{
		using namespace Dialogs;
		Dialog dialog;
		dialog.id = 8;
		dialog.place = { 700, 150, 1134, 384 };
		const auto add = [&](Kind kind, Area area, const char* text) {
			Control control;
			control.kind = kind;
			control.id = dialog.controls.size() + 1;
			control.area = area;
			control.text = text;
			control.isWrapped = area.Height() > 40;
			dialog.controls.push_back(control); };
		add(Kind::Text, { 20, 6, 410, 34 }, "Establish City");
		add(Kind::Text, { 17, 41, 169, 66 }, "City Name");
		add(Kind::Text, { 17, 70, 169, 95 }, "Mayor Name");
		add(Kind::Text, { 16, 98, 168, 123 }, "Difficulty Level");
		add(Kind::Edit, { 171, 41, 415, 60 }, "New City");
		add(Kind::Edit, { 171, 70, 415, 89 }, "Defacto");
		add(Kind::Check, { 170, 100, 243, 116 }, "Easy");
		add(Kind::Check, { 255, 100, 328, 116 }, "Medium");
		add(Kind::Check, { 340, 100, 413, 116 }, "Hard");
		add(Kind::Text, { 65, 121, 415, 187 }, "You will not be able to use the tools of the god or change the difficulty once the city is established. Make sure that the landscape is ready.");
		add(Kind::Button, { 9, 197, 189, 227 }, "Establish City");
		add(Kind::Button, { 245, 197, 425, 227 }, "Cancel");
		dialog.controls[6].isOn = true;
		Loosen(dialog, 34, 1.25f);
		AlignNames(dialog);
		return dialog;
	}

	Dialogs::Dialog ExampleQuestion()
	{
		using namespace Dialogs;
		Dialog dialog = ExampleQuery();
		dialog.place = { 760, 150, 1160, 330 };
		std::vector<Control> controls;
		for (const Control& control : dialog.controls) if ((control.kind == Kind::Button && !control.isLabel) || control.kind == Kind::Edit) controls.push_back(control);
		controls[0].kind = Kind::Text;
		controls[0].isWrapped = true;
		controls[0].area = { 20, 24, 380, 110 };
		controls[0].text = "The edges of your city are not as high as the ones of its neighbours. Do you want to change them now? This can move the ground below buildings near the edge.";
		controls[1].area = { 20, 130, 190, 160 };
		controls[1].text = "Yes";
		controls.push_back(controls[1]);
		controls[2].id = 99;
		controls[2].area = { 210, 130, 380, 160 };
		controls[2].text = "No";
		dialog.controls = controls;
		return dialog;
	}

	// A city that grows, with one line that began later, black and dark lines, and 12 bars for the demand.
	Statistics::Data ExampleStatistics()
	{
		using namespace Statistics;
		Data data;
		data.pollsTitle = "City Opinion Polls";
		data.periods = { "1 Year", "5 Years", "10 Years", "50 Years", "100 Years", "500 Years" };
		const char* const names[] = { "Environment", "Health", "Safety", "Traffic", "Education", "Land Value" };
		for (std::size_t n = 0; n < kPolls; ++n)
			data.polls[n] = { names[n], "Shows how good this service is in your city. To improve it, place more of its buildings in all of your residential zones and make sure that they are funded well enough for all of your sims. If this opinion stays in the green, the city grows.",
				static_cast<float>(n) * 0.19f + 0.03f, static_cast<float>(n) * 0.17f + 0.06f };
		const auto add = [&](uint32_t id, const char* title, bool hasBars, std::vector<std::pair<const char*, uint32_t>> plots) {
			Graph graph;
			graph.id = id; graph.title = title; graph.hasBars = hasBars;
			for (const auto& [name, colour] : plots) graph.plots.push_back({ name, colour, 0, 0, Combine::First, 1.0f });
			data.graphs.push_back(graph); };
		add(0x11, "Jobs & Population", false, { { "R-\xC2\xA7", 0x04FF62 }, { "R-\xC2\xA7\xC2\xA7", 0x02CF4F }, { "Commercial Service", 0x007EFF }, { "Dark", 0x040180 }, { "Recycled to Fresh Water", 0x000000 } });
		add(0x0E, "RCI Demand", true, { { "R-\xC2\xA7", 0x3FA34D }, { "Cs-\xC2\xA7", 0x2F5FB0 }, { "I-HT", 0xC8B030 }, { "I-D", 0xC8B030 } });
		for (const char* const title : { "Life Expectancy", "Education", "Mayor Rating", "Funds", "City Income/Expenses", "Commute Time", "Traffic Volume", "Crime", "Power", "Water", "Garbage" })
			add(static_cast<uint32_t>(data.graphs.size()) + 0x20, title, false, {});
		return data;
	}

	void FillExample(Statistics::Data& data, uint32_t id)
	{
		data.graph = id;
		if (id == 0x0E) { data.values.plots = { { 4200.0f }, { -1800.0f }, { 950.0f }, { 120.0f } }; return; }
		for (uint32_t n = 0; n <= 60; ++n) data.values.moments.push_back({ 2001 + n / 12, n % 12 + 1 });
		for (int plot = 0; plot < 5; ++plot)
		{
			std::vector<std::optional<float>> line;
			for (int n = 0; n <= 60; ++n)
				line.push_back(plot == 2 && n < 25 ? std::nullopt : std::optional(300.0f * static_cast<float>(5 - plot) * (1.0f + 0.05f * static_cast<float>(n)) + 200.0f * std::sin(static_cast<float>(n + plot * 9) * 0.3f)));
			data.values.plots.push_back(line);
		}
	}

	DataViews::Data ExampleDataViews()
	{
		DataViews::Data data;
		data.off = "All Off"; data.traffic = "Traffic"; data.desirability = "Desirability";
		const std::vector<DataViews::LegendRow> legend = DataViews::LegendOf({ 0x99FF0000, 0x99BB4400, 0x99887700, 0x9955AA00, 0x9933CC00, 0x9900FF00 }, { "Low Rating", " ", " ", " ", " ", "High Rating" });
		const std::pair<uint32_t, const char*> views[] = { { 0x05, "Fire Hazard" }, { 0x03, "Crime" }, { 0x1B, "Education" }, { 0x07, "Power" }, { 0x0A, "Water" }, { 0x1E, "Zones" }, { 0x01, "Mayor Rating" },
			{ 0x08, "Air Pollution" }, { 0x4C, "Road Traffic" }, { 0x28, "R-\xC2\xA7 Desirability" }, { 0x0C, "Parks Aura" }, { 0xC0, "Deathcare" } };
		for (const auto& [mode, title] : views) data.views.push_back({ mode, title, legend });
		return data;
	}

	// A window that stands on the toolbar, which begins at `bottom`.
	City::Room RoomOver(float bottom) { return { 0.0f, 0.0f, ImGui::GetIO().DisplaySize.x, bottom }; }

	City::Places ExamplePlaces(const City::Status& status, float scale, bool isMapOpen)
	{
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		return City::PlacesFor(Theme::layout, { screen.x, screen.y, scale }, City::Bar::ToolbarWidth(City::Toolbar(status.founded), scale), Map::Panel::Size(scale), isMapOpen);
	}

	// What to draw in every frame.
	std::function<void(float)> Scene(const std::string& name, const std::string& iconFolder)
	{
		if (name == "population" || name == "button")
			return [panel = Population::Panel(name == "population"), view = Population::BuildView(ExampleCity(), {})](float scale) mutable {
				panel.Draw(view, Population::EnglishTexts(), scale, true, City::Column{ Theme::Side::Left, Population::Panel::StandardTop(scale), 0.0f }); };
		const auto icons = std::make_shared<IconSet>();
		if (!iconFolder.empty())
			for (const auto& entry : std::filesystem::directory_iterator(iconFolder))
			{
				std::ifstream file(entry.path(), std::ios::binary);
				const std::string problem = icons->Replace(entry.path().stem().string(), std::string(std::istreambuf_iterator<char>(file), {}));
				if (!problem.empty()) std::printf("%s: %s\n", entry.path().string().c_str(), problem.c_str());
			}
		if (name == "buildings" || name == "nothing" || name == "submenus" || name == "submenu" || name == "terrain")
			return [icons, name, content = std::make_shared<Catalogue::Content>(ExampleContent()), panel = std::make_shared<Catalogue::Panel>(),
				frame = 0](float scale) mutable {
				using Catalogue::Category;
				if (frame++ == 0) panel->Open(name == "nothing" ? Category::Landmarks : name == "buildings" ? Category::All : name == "terrain" ? Category::Mountains : Category::Rail);
				// The first card: the submenu with the passenger stations.
				if (name == "submenu" && frame > 2)
				{
					ImGuiIO& io = ImGui::GetIO();
					io.AddMousePosEvent(io.DisplaySize.x * 0.5f - 150.0f * scale, 90.0f * scale);
					io.AddMouseButtonEvent(0, frame == 4);
				}
				panel->Draw(*content, true, City::EnglishTexts(), *icons, [](uint32_t) { return ImTextureID(); }, {}, RoomOver(480.0f * scale), scale); };
		const std::vector<std::string> pages = { "taxes", "departments", "ordinances", "loans", "neighbours", "year" };
		const auto page = std::find(pages.begin(), pages.end(), name);
		if (page != pages.end())
		{
			const auto panel = std::make_shared<Budget::Panel>();
			panel->Toggle();
			panel->Show(name == "year" ? Budget::Page::Taxes : static_cast<Budget::Page>(page - pages.begin()));
			return [panel, name, data = ExampleBudget(), frame = 0](float scale) mutable {
				// One click on the button of a new loan: the window asks to confirm it.
				if (name == "loans" && ++frame > 1)
				{
					ImGuiIO& io = ImGui::GetIO();
					io.AddMousePosEvent(io.DisplaySize.x * 0.5f - 60.0f * scale, 246.0f * scale);
					io.AddMouseButtonEvent(0, frame == 4);
				}
				// One click on the button for the amounts of a year.
				if (name == "year" && ++frame > 1)
				{
					ImGuiIO& io = ImGui::GetIO();
					io.AddMousePosEvent(io.DisplaySize.x * 0.5f + 230.0f * scale, 36.0f * scale);
					io.AddMouseButtonEvent(0, frame == 4);
				}
				// One click on a department: its buildings.
				if (name == "departments" && ++frame > 1)
				{
					ImGuiIO& io = ImGui::GetIO();
					io.AddMousePosEvent(io.DisplaySize.x * 0.5f - 200.0f * scale, 215.0f * scale);
					io.AddMouseButtonEvent(0, frame == 4);
				}
				panel->Draw(data, City::EnglishTexts(), {}, RoomOver(590.0f * scale), scale); };
		}
		if (name == "settings")
		{
			std::vector<Themes::Entry> found(3);
			const char* const texts[] = { "name = Light\npanel = #F5F6F8F4\nheader = #D6DEEAFA\naccent = #0A62A0\nstrong = #10141E\ntext = #343A48\ngood = #147A32\nbad = #B41E1E", "name = Orange\naccent = #FF8800",
				"name = A theme with a name that is much too long for its row" };
			for (std::size_t n = 0; n < found.size(); ++n) found[n] = { static_cast<uint32_t>(n + 1), Theme::Parse(texts[n]) };
			const auto panel = std::make_shared<Themes::Panel>();
			panel->Toggle();
			return [panel, themes = Themes::Arrange(found)](float scale) {
				panel->Draw(themes, 2, Theme::Edge::Top, City::EnglishTexts(), scale); };
		}
		if (name == "list")
		{
			// A light page of the game with dark letters, made dark as in the game.
			const auto page = std::make_shared<std::vector<uint32_t>>(360u * 120u, 0xFFEEEEDDu);
			for (std::size_t y = 0; y < 120; ++y)
				for (std::size_t x = 6; x < 300; ++x)
					if (y % 20 > 5 && y % 20 < 15 && x % 9 < 2 + y % 3) (*page)[y * 360 + x] = y / 20 == 2 ? 0xFFC02010u : 0xFF201810u;
			Dialogs::Recolour(*page, Theme::palette.panel, Theme::palette.strong);
			Dialogs::Dialog dialog = ExampleQuestion();
			dialog.controls[0].kind = Dialogs::Kind::Canvas;
			dialog.controls[0].area = { 20, 10, 380, 130 };
			return [icons, page, dialog, panel = std::make_shared<Dialogs::Panel>()](float scale) {
				static const Texture texture{ reinterpret_cast<const unsigned char*>(page->data()), 360, 120 };
				panel->Draw(dialog, [&](uint64_t control) { return control == dialog.controls[0].id ? Dialogs::Picture{ IdOf(texture), 360.0f, 120.0f } : Dialogs::Picture(); }, *icons, 1.5f * scale, 0.0f, ImGui::GetIO().DisplaySize.y); };
		}
		if (name == "queryheader" || name == "queryown")
		{
			Dialogs::Dialog dialog = ExampleQuery();
			dialog.look = *Dialogs::ParseLook(name == "queryheader" ? "mosaic: header=2E8B57" : "mosaic: background=own");
			// A frame of 48 by 48, and a drawing behind the texts: yellow and blue, to see every part of it.
			const auto frame = std::make_shared<std::vector<uint32_t>>(48u * 48u, 0xFF5A3C1Eu), art = std::make_shared<std::vector<uint32_t>>(276u * 268u);
			for (std::size_t n = 0; n < frame->size(); ++n) if ((n % 48 < 16) != (n / 48 < 16)) (*frame)[n] = 0xFF30B0D0u;
			for (std::size_t n = 0; n < art->size(); ++n) (*art)[n] = 0xFF301810u + static_cast<uint32_t>(n / 276 / 3) * 0x010000u + (n % 276 + n / 276) / 40 % 2 * 0x080808u;
			if (dialog.look.hasOwnBackground)
			{
				for (Dialogs::Control& control : dialog.controls) control.colour = control.colour == 0x770000 ? 0xFF9080u : 0xF4F8FFu;
				Dialogs::Control back, picture, band;
				band.kind = Dialogs::Kind::Fill;
				band.id = 1002;
				band.area = { 8, 8, 284, 36 };
				band.colour = 0x2E6B8F;
				back.kind = picture.kind = Dialogs::Kind::Picture;
				back.isBackground = picture.isBackground = back.isFrame = true;
				back.id = 1000;
				picture.id = 1001;
				back.area = { 0, 0, 292, 284 };
				picture.area = { 8, 8, 284, 276 };
				dialog.controls.back().isEnabled = dialog.controls[1].isEnabled = false;
				dialog.controls.insert(dialog.controls.begin(), { back, picture, band });
			}
			return [icons, frame, art, dialog, panel = std::make_shared<Dialogs::Panel>()](float scale) {
				static const Texture frameTexture{ reinterpret_cast<const unsigned char*>(frame->data()), 48, 48 }, artTexture{ reinterpret_cast<const unsigned char*>(art->data()), 276, 268 };
				panel->Draw(dialog, [](uint64_t control) { return control == 1000 ? Dialogs::Picture{ IdOf(frameTexture), 48.0f, 48.0f } : control == 1001 ? Dialogs::Picture{ IdOf(artTexture), 276.0f, 268.0f } : Dialogs::Picture(); }, *icons,
					1.5f * scale, 0.0f, ImGui::GetIO().DisplaySize.y); };
		}
		if (name == "advisors")
			return [icons, panel = std::make_shared<Dialogs::Panel>()](float scale) {
				panel->Draw(ExampleAdvisors(), [](uint64_t) { return Dialogs::Picture(); }, *icons, 1.5f * scale, 0.0f, ImGui::GetIO().DisplaySize.y); };
		if (name == "founding")
			return [icons, panel = std::make_shared<Dialogs::Panel>()](float scale) {
				panel->Draw(ExampleFounding(), [](uint64_t) { return Dialogs::Picture(); }, *icons, 1.5f * scale, 0.0f, ImGui::GetIO().DisplaySize.y); };
		if (name == "query" || name == "question")
			return [icons, panel = std::make_shared<Dialogs::Panel>(), dialog = name == "query" ? ExampleQuery() : ExampleQuestion()](float scale) {
				panel->Draw(dialog, [](uint64_t) { return Dialogs::Picture(); }, *icons, 1.5f * scale, 0.0f, ImGui::GetIO().DisplaySize.y); };
		if (name == "dataviews")
		{
			const DataViews::Data data = ExampleDataViews();
			const auto panel = std::make_shared<DataViews::Panel>();
			panel->Toggle();
			return [panel, data, frame = 0](float scale) mutable {
				// One click on a data view: the legend.
				ImGuiIO& io = ImGui::GetIO();
				if (++frame > 1) { io.AddMousePosEvent(io.DisplaySize.x - 200.0f * scale, 276.0f * scale); io.AddMouseButtonEvent(0, frame == 4); }
				panel->Draw(data, City::EnglishTexts(), false, City::Column{ Theme::Side::Right, 48.0f * scale, 590.0f * scale }, scale); };
		}
		if (name == "polls" || name == "graph" || name == "bars")
		{
			const auto panel = std::make_shared<Statistics::Panel>();
			const uint32_t page = name == "graph" ? 0x11 : name == "bars" ? 0x0E : Statistics::Panel::kPollsPage;
			panel->Show(page);
			Statistics::Data data = ExampleStatistics();
			if (page != Statistics::Panel::kPollsPage) FillExample(data, page);
			return [panel, data](float scale) { panel->Draw(data, City::EnglishTexts(), {}, RoomOver(590.0f * scale), scale); };
		}
		const auto bar = std::make_shared<City::Bar>(*icons);
		if (name == "region" || name == "regionempty")
		{
			City::RegionalCityData city;
			city.founded = name == "region";
			city.name = "Sarasota East Side"; city.mayor = "Ulisse Wolf"; city.funds = -12450; city.residents = 412330; city.commercialJobs = 96100; city.industrialJobs = 20480; city.mayorRating = 46;
			if (name == "region") bar->Open(&City::RegionToolbar().back());
			return [icons, bar, panel = Region::Panel(*icons), window = Region::CityWindow{ City::BuildCity(city, {}), {}, city.founded },
				status = City::BuildStatus(City::RegionData{ "Jonica", 21, 7697726, 2210400, 418900 }, {})](float scale) mutable {
				const ImVec2 screen = ImGui::GetIO().DisplaySize;
				const City::Places places = City::PlacesFor(Theme::layout, { screen.x, screen.y, scale }, City::Bar::ToolbarWidth(City::RegionToolbar(), scale), 0.0f, false);
				window.original = { 840.0f * scale, 420.0f * scale, window.city.founded ? 258.0f : 216.0f, window.city.founded ? 239.0f : 155.0f };
				bar->Draw(status, { { City::RegionButton::kNames, City::RegionButton::kTransport }, { City::RegionButton::kDelete } }, City::EnglishTexts(), scale, places);
				panel.DrawLegend(City::EnglishTexts(), scale, places.windows.bottom);
				panel.DrawCity(window, City::EnglishTexts(), scale, places.top, screen.y); };
		}
		if (name == "items" || name == "map") bar->Open(&City::Toolbar(true)[3]);
		// With everything that a theme can move: "layout" with the items of a tool, "layoutwindow" with the budget.
		const auto views = std::make_shared<DataViews::Panel>();
		const auto budget = std::make_shared<Budget::Panel>();
		if (name.starts_with("layout")) views->Toggle();
		if (name == "layouttop") Theme::layout = Theme::With(Theme::layout, Theme::Edge::Top);
		if (name == "layoutwindow") budget->Toggle();
		if (name == "map" || name.starts_with("layout"))
			return [icons, bar, views, budget, isWhole = name != "map", data = ExampleDataViews(), money = ExampleBudget(), population = Population::Panel(true), people = Population::BuildView(ExampleCity(), {}),
				panel = Map::Panel(), status = City::BuildStatus(ExampleStatus(true), {}), opensMenu = name == "layout", frame = 0](float scale) mutable {
				if (opensMenu && ++frame == 4) bar->Open(&City::Toolbar(true)[3]);
				static const Texture texture{ reinterpret_cast<const unsigned char*>(ExampleMap().Pixels().data()), 128, 128 };
				Map::View view;
				view.picture = IdOf(texture);
				view.turn = 1;
				view.hasCorners = true;
				view.corners = { Map::Point{ 0.45f, 0.3f }, Map::Point{ 0.8f, 0.45f }, Map::Point{ 0.7f, 0.7f }, Map::Point{ 0.4f, 0.55f } };
				const City::Places places = ExamplePlaces(status, scale, true);
				bar->Draw(status, City::EnglishTexts(), scale, places);
				panel.Draw(view, ImVec2(places.map.left, places.map.top), scale);
				if (!isWhole) return;
				budget->Draw(money, City::EnglishTexts(), {}, places.windows, scale);
				views->Draw(data, City::EnglishTexts(), false, places.dataViews, scale);
				population.Draw(people, Population::EnglishTexts(), scale, false, places.population, places.top); };
		return [icons, bar, status = City::BuildStatus(ExampleStatus(name != "newcity"), {})](float scale) { bar->Draw(status, City::EnglishTexts(), scale, ExamplePlaces(status, scale, false)); };
	}
}

int main(int count, char** arguments)
{
	if (count < 5) return 2;
	if (count > 5)
	{
		std::ifstream file(arguments[5], std::ios::binary);
		const Theme::File theme = Theme::Parse(std::string(std::istreambuf_iterator<char>(file), {}));
		if (theme.name.empty()) return 4;
		Theme::palette = theme.palette;
		Theme::layout = theme.layout;
	}
	const float scale = std::strtof(arguments[2], nullptr);
	const std::string name = arguments[4];
	const bool isWindow = name == "taxes" || name == "departments" || name == "ordinances" || name == "loans" || name == "neighbours" || name == "year" || name == "query" || name == "queryheader" || name == "queryown" || name == "question" || name == "founding" || name == "list" ||
		name == "polls" || name == "graph" || name == "bars" || name == "dataviews" || name == "settings";
	const bool wide = name != "population" && name != "button";
	Picture picture{ int((wide ? 1920 : 440) * scale), int((name == "buildings" || name == "nothing" || name == "submenus" || name == "submenu" || name == "terrain" || name == "map" ? 500 : name.starts_with("layout") || name.starts_with("region") ? 1080 : isWindow ? 600 : wide ? 260 : 620) * scale), {} };
	picture.rgb.resize(std::size_t(picture.width * picture.height) * 3);
	for (int y = 0; y < picture.height; ++y)
		for (int x = 0; x < picture.width; ++x)
		{
			// A light and dark ground, to judge the transparency.
			const bool light = (x / 48 + y / 48) % 2 == 0;
			float* const out = &picture.rgb[std::size_t(y * picture.width + x) * 3];
			out[0] = light ? 0.52f : 0.36f;
			out[1] = light ? 0.58f : 0.44f;
			out[2] = light ? 0.42f : 0.34f;
		}

	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.DisplaySize = ImVec2(float(picture.width), float(picture.height));
	io.DeltaTime = 1.0f / 60.0f;
	// One fixed size: the old way of ImGui, which needs no texture updates.
	ImFontConfig config;
	config.OversampleH = 1;
	if (!io.Fonts->AddFontFromFileTTF(arguments[1], 17.0f * scale, &config)) return 3;
	unsigned char* font = nullptr;
	int fontWidth = 0, fontHeight = 0;
	io.Fonts->GetTexDataAsRGBA32(&font, &fontWidth, &fontHeight);
	const Texture fontTexture{ font, fontWidth, fontHeight };
	io.Fonts->SetTexID(IdOf(fontTexture));

	const std::function<void(float)> draw = Scene(name, count > 6 ? arguments[6] : "");
	for (int frame = 0; frame < 8; ++frame)      // ImGui shows a new window from its second frame; a click needs some more
	{
		ImGui::NewFrame();
		draw(scale);
		ImGui::Render();
	}

	const ImDrawData* const data = ImGui::GetDrawData();
	for (const ImDrawList* const list : data->CmdLists)
		for (const ImDrawCmd& command : list->CmdBuffer)
			for (unsigned n = 0; n < command.ElemCount; n += 3)
			{
				const ImDrawVert* v[3];
				for (unsigned k = 0; k < 3; ++k)
					v[k] = &list->VtxBuffer[int(command.VtxOffset + list->IdxBuffer[int(command.IdxOffset + n + k)])];
				Triangle(picture, v, command.ClipRect, *(const Texture*)(intptr_t)command.GetTexID());
			}

	std::FILE* const file = std::fopen(arguments[3], "wb");
	if (!file) return 4;
	std::fprintf(file, "P6\n%d %d\n255\n", picture.width, picture.height);
	for (const float value : picture.rgb) std::fputc(int(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f), file);
	std::fclose(file);
	ImGui::DestroyContext();
	return data->TotalVtxCount > 0 ? 0 : 5;
}
