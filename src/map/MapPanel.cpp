#include "map/MapPanel.h"
#include "core/Theme.h"

namespace
{
	constexpr float kSize = 220.0f;      // at scale 1, for a game window 1080 pixels high
	constexpr float kBorder = 4.0f;
	constexpr float kMargin = 6.0f;

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

	ImVec2 At(ImVec2 from, float size, Map::Point point) { return ImVec2(from.x + point.x * size, from.y + point.y * size); }
}

float Map::Panel::Reserved(float scale) const { return open_ ? (kSize + kBorder * 2.0f + kMargin * 2.0f) * scale : 0.0f; }

std::optional<Map::Point> Map::Panel::Draw(const View& view, float bottom, float scale)
{
	if (!open_) return std::nullopt;
	std::optional<Point> target;
	const float whole = (kSize + kBorder * 2.0f) * scale;
	// On the right: the menus of the game open on the left.
	const ImVec2 at(ImGui::GetIO().DisplaySize.x - kMargin * scale - whole, bottom - whole);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(ImVec2(whole, whole));
	if (ImGui::Begin("##SC4MosaicMap", nullptr, kWindowFlags))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const float size = kSize * scale;
		const ImVec2 from(at.x + kBorder * scale, at.y + kBorder * scale);
		const ImVec2 end(from.x + size, from.y + size);
		draw->AddRectFilled(at, ImVec2(at.x + whole, at.y + whole), Theme::palette.panel);
		draw->AddRect(at, ImVec2(at.x + whole, at.y + whole), Theme::palette.edge);
		if (view.picture)
		{
			// The picture is north up: its corners are turned instead.
			const auto corner = [&](float x, float y) { return At(from, size, CityToMap({ x, y }, view.turn)); };
			draw->AddImageQuad(view.picture, corner(0, 0), corner(1, 0), corner(1, 1), corner(0, 1));
		}
		if (view.hasCorners)
		{
			ImVec2 points[4];
			for (std::size_t n = 0; n < 4; ++n) points[n] = At(from, size, CityToMap(view.corners[n], view.turn));
			draw->PushClipRect(from, end, true);
			draw->AddPolyline(points, 4, Theme::palette.strong, std::max(1.5f * scale, 1.0f), ImDrawFlags_Closed);
			draw->PopClipRect();
		}

		ImGui::SetCursorScreenPos(from);
		ImGui::InvisibleButton("map", ImVec2(size, size));
		if (ImGui::IsItemActive())
		{
			const ImVec2 mouse = ImGui::GetIO().MousePos;
			const Point map{ std::clamp((mouse.x - from.x) / size, 0.0f, 1.0f), std::clamp((mouse.y - from.y) / size, 0.0f, 1.0f) };
			target = MapToCity(map, view.turn);
		}
	}
	ImGui::End();
	ImGui::PopStyleVar(2);
	return target;
}
