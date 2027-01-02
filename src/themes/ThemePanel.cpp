#include "themes/ThemePanel.h"
#include "core/Theme.h"

#include <algorithm>

namespace
{
	using namespace Themes;
	using City::Text;

	// At scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 420.0f;
		constexpr float kHeader = 40.0f;
		constexpr float kRow = 44.0f;
		constexpr std::size_t kMostRows = 8;   // more of them scroll
		constexpr float kPadding = 14.0f;
		constexpr float kText = 17.0f;
		constexpr float kSmallText = 14.0f;
		constexpr float kSample = 84.0f;
		constexpr float kButton = 44.0f;
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

	class StyleScope
	{
	public:
		explicit StyleScope(float scale)
		{
			ImGui::PushFont(nullptr, Size::kText * scale);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f * scale);
			ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 0.0f);
		}
		~StyleScope()
		{
			ImGui::PopStyleVar(6);
			ImGui::PopFont();
		}
		StyleScope(const StyleScope&) = delete;
		StyleScope& operator=(const StyleScope&) = delete;
	};

	// A small window in the colours of a theme.
	void DrawSample(ImDrawList* draw, const Theme::Palette& colours, ImVec2 from, ImVec2 to, float scale)
	{
		const float title = from.y + (to.y - from.y) * 0.36f, unit = 3.0f * scale;
		draw->AddRectFilled(from, to, Theme::Opaque(colours.panel));
		draw->AddRectFilled(from, ImVec2(to.x, title), Theme::Opaque(colours.header));
		draw->AddRectFilled(ImVec2(from.x + unit * 2.0f, from.y + unit), ImVec2(from.x + unit * 9.0f, title - unit), colours.accent);
		float x = from.x + unit * 2.0f;
		for (const ImU32 colour : { colours.strong, colours.text, colours.good, colours.bad })
		{
			draw->AddRectFilled(ImVec2(x, title + unit * 1.5f), ImVec2(x + unit * 4.0f, to.y - unit * 1.5f), colour);
			x += unit * 6.0f;
		}
		draw->AddRect(from, to, Theme::palette.edge);
	}

	bool DrawRow(const Entry& theme, bool isChosen, float width, float scale)
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const ImVec2 from = ImGui::GetCursorScreenPos(), to(from.x + width, from.y + Size::kRow * scale);
		const float pad = Size::kPadding * scale, middle = (from.y + to.y) * 0.5f;
		if (isChosen) draw->AddRectFilled(from, to, Theme::palette.open);
		ImGui::PushID(static_cast<int>(theme.id));
		const bool isClicked = Theme::HotArea(draw, "theme", from, to);
		ImGui::PopID();
		const float name = from.x + pad * 2.0f + Size::kSample * scale;
		DrawSample(draw, theme.file.palette, ImVec2(from.x + pad, from.y + 7.0f * scale), ImVec2(from.x + pad + Size::kSample * scale, to.y - 7.0f * scale), scale);
		draw->PushClipRect(from, ImVec2(to.x - pad, to.y), true);
		Theme::TextAt(draw, name, middle, isChosen ? Theme::palette.strong : Theme::palette.text, theme.file.name);
		draw->PopClipRect();
		if (name + ImGui::CalcTextSize(theme.file.name.c_str()).x > to.x - pad && ImGui::IsItemHovered()) Theme::WholeTextTip(theme.file.name);
		return isClicked;
	}
}

std::optional<uint32_t> Themes::Panel::Draw(const std::vector<Entry>& themes, uint32_t chosen, const City::Texts& texts, float scale)
{
	if (!open_) return std::nullopt;
	const StyleScope style(scale);
	const Theme::ImGuiColours colours;
	const float width = Size::kWidth * scale, header = Size::kHeader * scale, pad = Size::kPadding * scale;
	const float list = static_cast<float>(std::min(themes.size(), Size::kMostRows)) * Size::kRow * scale;
	const std::string& note = Get(texts, Text::AboutThemes);
	const float small = Size::kSmallText * scale;
	const float noteHeight = ImGui::GetFont()->CalcTextSizeA(small, FLT_MAX, width - pad * 2.0f, note.c_str()).y + pad * 2.0f;
	const ImVec2 screen = ImGui::GetIO().DisplaySize, size(width, header * 2.0f + list + noteHeight);
	const ImVec2 at((screen.x - size.x) * 0.5f, std::max((screen.y - size.y) * 0.5f, 0.0f)), end(at.x + size.x, at.y + size.y);
	std::optional<uint32_t> clicked;
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (isNew_) ImGui::SetNextWindowFocus();   // over the other windows
	isNew_ = false;
	if (ImGui::Begin("##SC4MosaicSettings", nullptr, kWindowFlags))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		draw->AddRectFilled(at, end, Theme::Opaque(Theme::palette.panel));
		draw->AddRectFilled(at, ImVec2(end.x, at.y + header), Theme::Opaque(Theme::palette.header));
		Theme::TextAt(draw, at.x + pad, at.y + header * 0.5f, Theme::palette.accent, Get(texts, Text::MosaicSettings));
		if (Theme::HotArea(draw, "close", ImVec2(end.x - header, at.y), ImVec2(end.x, at.y + header))) Close();
		Theme::Cross(draw, ImVec2(end.x - header * 0.5f, at.y + header * 0.5f), header * 0.15f, scale);
		Theme::TextAt(draw, at.x + pad, at.y + header * 1.5f, Theme::palette.strong, Get(texts, Text::Themes));
		ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + header * 2.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
		if (ImGui::BeginChild("list", ImVec2(width, list), ImGuiChildFlags_None, ImGuiWindowFlags_NoNav))
			for (const Entry& theme : themes)
				if (DrawRow(theme, theme.id == chosen, ImGui::GetContentRegionAvail().x, scale)) clicked = theme.id;
		ImGui::EndChild();
		ImGui::PopStyleVar();
		const float line = at.y + header * 2.0f + list;
		draw->AddLine(ImVec2(at.x, line), ImVec2(end.x, line), Theme::palette.line);
		draw->AddText(nullptr, small, ImVec2(at.x + pad, line + pad), Theme::palette.quiet, note.c_str(), nullptr, width - pad * 2.0f);
		draw->AddRect(at, end, Theme::palette.edge);
	}
	ImGui::End();
	return clicked;
}

void Themes::Panel::DrawButton(const IconSet& icons, const City::Texts& texts, std::span<const City::Box> taken, float scale)
{
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const float size = Size::kButton * scale;
	button_ = FreeCorner(taken, button_, screen.x, screen.y, size, City::BarSize::kGap * scale);
	const ImVec2 at(button_->left, button_->top), end(button_->Right(), button_->Bottom());
	const StyleScope style(scale);
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(ImVec2(size, size));
	if (ImGui::Begin("##SC4MosaicSettingsButton", nullptr, kWindowFlags | ImGuiWindowFlags_NoBringToFrontOnFocus))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		draw->AddRectFilled(at, end, open_ ? Theme::palette.header : Theme::palette.panel);
		const bool isClicked = Theme::HotArea(draw, "settings", at, end);
		if (ImGui::IsItemHovered()) Theme::Tip(Get(texts, Text::MosaicSettings), 8.0f * scale, 300.0f * scale);
		draw->AddRect(at, end, Theme::palette.edge);
		icons.Draw(draw, "themes", ImVec2((at.x + end.x) * 0.5f, (at.y + end.y) * 0.5f), size * 0.6f);
		if (isClicked) Toggle();
	}
	ImGui::End();
}
