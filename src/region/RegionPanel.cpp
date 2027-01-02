#include "region/RegionPanel.h"
#include "core/Theme.h"
#include "dialogs/DialogModel.h"

#include <algorithm>
#include <cmath>

namespace
{
	using City::Text;

	// At scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 300.0f;
		constexpr float kHeader = 40.0f;
		constexpr float kRow = 25.0f;
		constexpr float kPadding = 14.0f;
		constexpr float kText = 17.0f;
		constexpr float kSmallText = 15.0f;
		constexpr float kButton = 34.0f;
		constexpr float kGap = 8.0f;
		constexpr float kIcon = 20.0f;
		constexpr float kLegend = 220.0f;
		constexpr float kSample = 46.0f;
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

	class StyleScope
	{
	public:
		explicit StyleScope(float scale)
		{
			ImGui::PushFont(nullptr, Size::kText * scale);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
		}
		~StyleScope()
		{
			ImGui::PopStyleVar(3);
			ImGui::PopFont();
		}
		StyleScope(const StyleScope&) = delete;
		StyleScope& operator=(const StyleScope&) = delete;
	};

	// Made smaller when it does not fit.
	void Fit(ImDrawList* draw, const std::string& text, ImVec2 from, ImVec2 to, float align, float size, ImU32 colour)
	{
		const float room = to.x - from.x, width = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text.c_str()).x;
		const float fitting = width > room ? std::max(size * room / width, size * 0.6f) : size;
		const float free = std::max(room - width * fitting / size, 0.0f);
		draw->PushClipRect(from, to, true);
		draw->AddText(nullptr, fitting, ImVec2(from.x + free * align, (from.y + to.y - fitting) * 0.5f), colour, text.c_str());
		draw->PopClipRect();
	}

	// The lines of the map. Their colours are in the picture 0x6BBE7795 of the original legend.
	struct Line
	{
		Text label;
		uint32_t colour;         // 0xRRGGBB
		bool isDashed = false;
	};
	constexpr Line kLines[] = { { Text::Highway, 0xB31815 }, { Text::Road, 0x939392 }, { Text::RailLine, 0x000000 }, { Text::ElevatedRail, 0x7800B4 }, { Text::FerryRoute, 0x30305F, true } };
	constexpr uint32_t kMapGround = 0xD9DFE4;   // under them, so that the dark ones can be seen

	ImU32 Solid(uint32_t rgb) { return IM_COL32(rgb >> 16 & 0xFF, rgb >> 8 & 0xFF, rgb & 0xFF, 255); }
}

City::Box Region::PlaceCity(const City::Box& original, float width, float height, float screenWidth, float top, float bottom)
{
	constexpr float kMargin = 1.0f;   // nothing of the original may be seen at the edge
	const float w = std::max(width, original.width + kMargin * 2.0f), h = std::max(height, original.height + kMargin * 2.0f);
	const float left = std::floor(Dialogs::Position(original.left, original.width, w, screenWidth));
	const float over = std::min(std::max(original.Bottom() + kMargin - h, top), std::max(original.top, 0.0f));
	return { left, std::floor(std::min(over, std::max(bottom - h, top))), w, h };
}

uint32_t Region::Panel::DrawCity(const CityWindow& window, const City::Texts& texts, float scale, float top, float bottom, bool isBehind)
{
	const City::RegionalCity& city = window.city;
	struct Row { Text label; const std::string& value; ImU32 colour; };
	constexpr Text kLevels[] = { Text::Easy, Text::Medium, Text::Hard };
	const ImU32 strong = Theme::palette.strong;
	const Row rows[] = { { Text::Funds, city.funds, city.fundsAreNegative ? Theme::palette.bad : strong }, { Text::Residents, city.residents, strong },
		{ Text::CommercialJobs, city.commercialJobs, strong }, { Text::IndustrialJobs, city.industrialJobs, strong }, { Text::MayorRating, city.rating, strong },
		{ Text::Difficulty, Get(texts, kLevels[city.difficulty]), strong } };
	const std::size_t rowCount = city.founded ? std::size(rows) : 0;

	// At least as large as the original, which stays under it.
	const float header = Size::kHeader * scale, row = Size::kRow * scale, pad = Size::kPadding * scale, button = Size::kButton * scale, gap = Size::kGap * scale;
	const float mayor = city.founded ? row : 0.0f;
	const float needed = header + gap + mayor + row * static_cast<float>(rowCount) + gap + (button + gap) * 2.0f;
	const City::Box place = PlaceCity(window.original, Size::kWidth * scale, needed, ImGui::GetIO().DisplaySize.x, top, bottom);
	const ImVec2 at(place.left, place.top), size(place.width, place.height);
	const ImVec2 end(at.x + size.x, at.y + size.y);
	uint32_t clicked = 0;

	const StyleScope style(scale);
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	// Over the bars, where the original can be too.
	if (!hadCity_ && !isBehind) ImGui::SetNextWindowFocus();
	hadCity_ = true;
	if (ImGui::Begin("##SC4MosaicRegionCity", nullptr, (kWindowFlags & ~ImGuiWindowFlags_NoBringToFrontOnFocus) | (isBehind ? ImGuiWindowFlags_NoInputs : 0)))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const float left = at.x + pad, right = end.x - pad;
		draw->AddRectFilled(at, end, Theme::Opaque(Theme::palette.panel));
		draw->AddRectFilled(at, ImVec2(end.x, at.y + header), Theme::Opaque(Theme::palette.header));
		Fit(draw, city.founded ? city.name : Get(texts, Text::StartCity), ImVec2(left, at.y), ImVec2(end.x - header, at.y + header), 0.0f, Size::kText * scale, Theme::palette.accent);
		if (Theme::HotArea(draw, "close", ImVec2(end.x - header, at.y), ImVec2(end.x, at.y + header))) clicked = CityButton::kClose;
		Theme::Cross(draw, ImVec2(end.x - header * 0.5f, at.y + header * 0.5f), header * 0.15f, scale);

		const float text = Size::kSmallText * scale;
		float y = at.y + header + gap;
		if (city.founded) Fit(draw, city.mayor, ImVec2(left, y), ImVec2(right, y + row), 0.0f, text, Theme::palette.quiet);
		y += mayor;
		for (std::size_t n = 0; n < rowCount; ++n, y += row)
		{
			const float middle = left + (right - left) * 0.62f;
			Fit(draw, Get(texts, rows[n].label), ImVec2(left, y), ImVec2(middle, y + row), 0.0f, text, Theme::palette.text);
			Fit(draw, rows[n].value, ImVec2(middle, y), ImVec2(right, y + row), 1.0f, text, rows[n].colour);
			draw->AddLine(ImVec2(left, y + row), ImVec2(right, y + row), Theme::palette.line);
		}

		const auto drawButton = [&](const char* icon, Text label, ImVec2 from, ImVec2 to, uint32_t id, bool isMain) {
			const float picture = Size::kIcon * scale;
			draw->AddRectFilled(from, to, isMain ? Theme::palette.open : Theme::palette.card);
			draw->AddRect(from, to, Theme::palette.edge);
			ImGui::PushID(static_cast<int>(id));
			if (Theme::HotArea(draw, icon, from, to)) clicked = id;
			ImGui::PopID();
			icons_.Draw(draw, icon, ImVec2(from.x + gap + picture * 0.5f, (from.y + to.y) * 0.5f), picture);
			Fit(draw, Get(texts, label), ImVec2(from.x + gap * 1.75f + picture, from.y), ImVec2(to.x - gap * 0.5f, to.y), 0.0f, text, Theme::palette.strong); };
		const float last = end.y - gap - button, play = last - gap - button, half = (left + right) * 0.5f;
		drawButton("speed1", city.founded ? Text::PlayCity : Text::StartCity, ImVec2(left, play), ImVec2(right, play + button), CityButton::kPlay, true);
		drawButton("importcity", Text::ImportCity, ImVec2(left, last), ImVec2(window.canDelete ? half - gap * 0.5f : right, last + button), CityButton::kImport, false);
		if (window.canDelete) drawButton("bulldoze", Text::DeleteCity, ImVec2(half + gap * 0.5f, last), ImVec2(right, last + button), CityButton::kDelete, false);
		draw->AddRect(at, end, Theme::palette.edge);
	}
	ImGui::End();
	return clicked;
}

void Region::Panel::DrawLegend(const City::Texts& texts, float scale, float bottom)
{
	struct Place { Text label; const char* icon; };
	constexpr Place kPlaces[] = { { Text::Airport, "airport" }, { Text::Seaport, "seaport" } };
	const float header = Size::kHeader * scale, row = Size::kRow * scale, pad = Size::kPadding * scale, sample = Size::kSample * scale, text = Size::kSmallText * scale;
	const ImVec2 size(Size::kLegend * scale, header + row * static_cast<float>(std::size(kLines) + std::size(kPlaces)) + pad);
	const ImVec2 at(ImGui::GetIO().DisplaySize.x - size.x - City::BarSize::kGap * scale, bottom - size.y), end(at.x + size.x, at.y + size.y);
	const StyleScope style(scale);
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin("##SC4MosaicRegionLegend", nullptr, kWindowFlags))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		draw->AddRectFilled(at, end, Theme::palette.panel);
		draw->AddRectFilled(at, ImVec2(end.x, at.y + header), Theme::palette.header);
		Fit(draw, Get(texts, Text::TransportMap), ImVec2(at.x + pad, at.y), ImVec2(end.x - pad, at.y + header), 0.0f, Size::kText * scale, Theme::palette.accent);
		float y = at.y + header + pad * 0.5f;
		const float name = at.x + pad * 1.75f + sample;
		for (const Line& line : kLines)
		{
			const float middle = y + row * 0.5f, from = at.x + pad, to = from + sample, half = 2.0f * scale, dash = sample / 7.0f;
			draw->AddRectFilled(ImVec2(from, y + 4.0f * scale), ImVec2(to, y + row - 4.0f * scale), Solid(kMapGround));
			if (line.isDashed) for (int n = 1; n < 6; n += 2) draw->AddRectFilled(ImVec2(from + dash * static_cast<float>(n), middle - half), ImVec2(from + dash * static_cast<float>(n + 1), middle + half), Solid(line.colour));
			else draw->AddRectFilled(ImVec2(from + dash * 0.5f, middle - half), ImVec2(to - dash * 0.5f, middle + half), Solid(line.colour));
			Fit(draw, Get(texts, line.label), ImVec2(name, y), ImVec2(end.x - pad, y + row), 0.0f, text, Theme::palette.text);
			y += row;
		}
		for (const Place& place : kPlaces)
		{
			icons_.Draw(draw, place.icon, ImVec2(at.x + pad + sample * 0.5f, y + row * 0.5f), Size::kIcon * scale);
			Fit(draw, Get(texts, place.label), ImVec2(name, y), ImVec2(end.x - pad, y + row), 0.0f, text, Theme::palette.text);
			y += row;
		}
		draw->AddRect(at, end, Theme::palette.edge);
	}
	ImGui::End();
}
