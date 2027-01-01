// Draws the windows of MOSAIC into a picture without the game, to look at a change before trying it in SimCity 4.
// Usage: preview <font.ttf> <scale> <out.ppm> <population|button|city|items|newcity|buildings|nothing|map>
// Build: see the "windows" job of .github/workflows/tests.yml.

#include "catalogue/CataloguePanel.h"
#include "city/CityBar.h"
#include "map/MapPanel.h"
#include "population/PopulationPanel.h"

#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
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

	std::vector<Catalogue::Building> ExampleBuildings()
	{
		struct Example { const char* name; uint32_t group, cost; Catalogue::Availability availability; };
		constexpr auto available = Catalogue::Availability::Available;
		const Example examples[] = {
			{ "Small Police Station", 0x1500, 150, available }, { "Large Police Station", 0x1501, 500, available },
			{ "Fire Station", 0x1502, 400, available }, { "Elementary School", 0x1503, 150, available },
			{ "High School with a name that is much too long for its card, as plugins like to have", 0x1504, 300, available },
			{ "University", 0x150B, 15000, Catalogue::Availability::NotYet }, { "Mayor's House", 0x150B, 0, Catalogue::Availability::AlreadyBuilt },
			{ "Coal Power Plant", 0x1400, 9500, available }, { "Water Tower", 0x1401, 250, available }, { "Small Park", 0x1006, 40, available } };
		std::vector<Catalogue::Building> buildings;
		for (int copy = 0; copy < 4; ++copy)
			for (const Example& example : examples)
			{
				Catalogue::Building building;
				building.lot = 1;
				building.name = example.name;
				building.cost = example.cost;
				building.order = static_cast<uint32_t>(copy);
				building.categories = Catalogue::CategoryBits(std::span(&example.group, 1));
				building.availability = example.availability;
				Catalogue::Prepare(building);
				buildings.push_back(building);
			}
		return buildings;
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

	// What to draw in every frame.
	std::function<void(float)> Scene(const std::string& name)
	{
		if (name == "population" || name == "button")
			return [panel = Population::Panel(name == "population"), view = Population::BuildView(ExampleCity(), {})](float scale) mutable {
				panel.Draw(view, Population::EnglishTexts(), scale); };
		const auto icons = std::make_shared<IconSet>();
		if (name == "buildings" || name == "nothing")
			return [icons, buildings = ExampleBuildings(), panel = std::make_shared<Catalogue::Panel>(), frame = 0,
				category = name == "nothing" ? Catalogue::Category::Landmarks : Catalogue::Category::All](float scale) mutable {
				if (frame++ == 0) panel->Open(category);
				panel->Draw(buildings, true, City::EnglishTexts(), *icons, [](uint32_t) { return ImTextureID(); }, {},
					480.0f * scale, scale); };
		const auto bar = std::make_shared<City::Bar>(*icons);
		if (name == "items" || name == "map") bar->Open(&City::Toolbar(true)[3]);
		if (name == "map")
			return [icons, bar, panel = Map::Panel(), status = City::BuildStatus(ExampleStatus(true), {})](float scale) mutable {
				static const Texture texture{ reinterpret_cast<const unsigned char*>(ExampleMap().Pixels().data()), 128, 128 };
				Map::View view;
				view.picture = IdOf(texture);
				view.turn = 1;
				view.hasCorners = true;
				view.corners = { Map::Point{ 0.45f, 0.3f }, Map::Point{ 0.8f, 0.45f }, Map::Point{ 0.7f, 0.7f }, Map::Point{ 0.4f, 0.55f } };
				bar->Draw(status, City::EnglishTexts(), scale, panel.Reserved(scale));
				panel.Draw(view, ImGui::GetIO().DisplaySize.y - City::Bar::StatusHeight(scale) - 6.0f * scale, scale); };
		return [icons, bar, status = City::BuildStatus(ExampleStatus(name != "newcity"), {})](float scale) { bar->Draw(status, City::EnglishTexts(), scale, 0.0f); };
	}
}

int main(int count, char** arguments)
{
	if (count < 5) return 2;
	const float scale = std::strtof(arguments[2], nullptr);
	const std::string name = arguments[4];
	const bool wide = name != "population" && name != "button";
	Picture picture{ int((wide ? 1920 : 440) * scale), int((name == "buildings" || name == "nothing" || name == "map" ? 500 : wide ? 260 : 620) * scale), {} };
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

	const std::function<void(float)> draw = Scene(name);
	for (int frame = 0; frame < 3; ++frame)      // ImGui shows a new window from its second frame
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
