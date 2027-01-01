// The bars are drawn by hand on empty ImGui windows. ImGui has one style for every plugin of the player: nothing here
// changes it for good, every push has its pop.

#include "city/CityBar.h"

#include <algorithm>

namespace
{
	using namespace City;

	namespace Colour
	{
		constexpr ImU32 kPanel = IM_COL32(18, 19, 22, 220);
		constexpr ImU32 kStatus = IM_COL32(12, 13, 15, 236);
		constexpr ImU32 kEdge = IM_COL32(96, 98, 106, 120);
		constexpr ImU32 kLine = IM_COL32(255, 255, 255, 36);
		constexpr ImU32 kStrong = IM_COL32(255, 255, 255, 255);
		constexpr ImU32 kText = IM_COL32(206, 208, 214, 255);
		constexpr ImU32 kAccent = IM_COL32(104, 196, 236, 255);
		constexpr ImU32 kGood = IM_COL32(112, 214, 130, 255);
		constexpr ImU32 kBad = IM_COL32(255, 138, 124, 255);
		constexpr ImU32 kHover = IM_COL32(255, 255, 255, 40);
		constexpr ImU32 kOpen = IM_COL32(104, 196, 236, 70);
		constexpr ImU32 kBarGround = IM_COL32(255, 255, 255, 30);
		constexpr ImU32 kDemands[] = { IM_COL32(96, 200, 84, 255), IM_COL32(92, 148, 240, 255), IM_COL32(232, 200, 64, 255) };
	}

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kStatus = 40.0f;
		constexpr float kTool = 48.0f;
		constexpr float kToolbarPadding = 4.0f;
		constexpr float kToolbarGap = 6.0f;
		constexpr float kGroupSpace = 13.0f;
		constexpr float kToolIcon = 30.0f;
		constexpr float kItem = 34.0f;
		constexpr float kItemPadding = 14.0f;
		constexpr float kSwatch = 14.0f;
		constexpr float kItemIcon = 20.0f;
		constexpr float kText = 17.0f;
		constexpr float kStatusIcon = 20.0f;
		constexpr float kPadding = 16.0f;
		constexpr float kSpeed = 34.0f;
		constexpr float kDemandBar = 46.0f;
		constexpr float kDemandHeight = 8.0f;
		constexpr float kReturn = 44.0f;
		constexpr float kReturnLeft = 68.0f;   // beside the button of the population panel
		constexpr float kReturnTop = 48.0f;
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

	// Text, font and window settings of the bars, for as long as the object lives.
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

	bool BeginAt(const char* name, ImVec2 position, ImVec2 size)
	{
		ImGui::SetNextWindowPos(position);
		ImGui::SetNextWindowSize(size);
		return ImGui::Begin(name, nullptr, kWindowFlags);
	}

	float TextWidth(const std::string& text) { return ImGui::CalcTextSize(text.c_str()).x; }

	// Text with its middle at `middle`. Returns where it ends.
	float TextAt(ImDrawList* draw, float x, float middle, ImU32 colour, const std::string& text)
	{
		draw->AddText(ImVec2(x, middle - ImGui::GetTextLineHeight() * 0.5f), colour, text.c_str());
		return x + TextWidth(text);
	}

	// An invisible button that lights up under the mouse.
	bool HotArea(ImDrawList* draw, const char* id, ImVec2 from, ImVec2 to)
	{
		ImGui::SetCursorScreenPos(from);
		const bool clicked = ImGui::InvisibleButton(id, ImVec2(to.x - from.x, to.y - from.y));
		if (ImGui::IsItemHovered()) draw->AddRectFilled(from, to, Colour::kHover);
		return clicked;
	}

	// A label over the thing the mouse is on. ImGui's own tooltip would use the colours of other plugins.
	void Hint(const std::string& text, float x, float bottom, float scale)
	{
		ImDrawList* const draw = ImGui::GetForegroundDrawList();
		const ImVec2 pad(10.0f * scale, 5.0f * scale);
		const float width = TextWidth(text) + pad.x * 2.0f;
		const float left = std::clamp(x - width * 0.5f, 0.0f, std::max(ImGui::GetIO().DisplaySize.x - width, 0.0f));
		const ImVec2 from(left, bottom - ImGui::GetTextLineHeight() - pad.y * 2.0f);
		const ImVec2 to(left + width, bottom);
		draw->AddRectFilled(from, to, Colour::kStatus);
		draw->AddRect(from, to, Colour::kEdge);
		draw->AddText(ImVec2(from.x + pad.x, from.y + pad.y), Colour::kStrong, text.c_str());
	}

	struct SpeedButton
	{
		Speed speed;
		const char* icon;
		uint32_t command;
	};

	// The commands of the original speed buttons.
	constexpr SpeedButton kSpeeds[] = {
		{ Speed::Paused, "pause", 0x6A935CAD },
		{ Speed::Slow, "speed1", 0x6A935CB0 },
		{ Speed::Medium, "speed2", 0x6A935CB2 },
		{ Speed::Fast, "speed3", 0x6A935CB5 },
	};

	void DrawDemand(ImDrawList* draw, const Status& status, std::size_t letter, float left, float middle, float scale)
	{
		const float width = Size::kDemandBar * scale;
		const float half = Size::kDemandHeight * 0.5f * scale;
		const float centre = left + width * 0.5f;
		const float end = centre + status.demandBars[letter] * width * 0.5f;
		draw->AddRectFilled(ImVec2(left, middle - half), ImVec2(left + width, middle + half), Colour::kBarGround);
		draw->AddRectFilled(ImVec2(std::min(centre, end), middle - half), ImVec2(std::max(centre, end), middle + half), Colour::kDemands[letter]);
		draw->AddLine(ImVec2(centre, middle - half * 1.6f), ImVec2(centre, middle + half * 1.6f), Colour::kText);
	}

	float ToolbarWidth(std::span<const Tool> tools, float scale)
	{
		float width = Size::kToolbarPadding * 2.0f;
		for (const Tool& tool : tools) width += Size::kTool + (tool.startsGroup ? Size::kGroupSpace : 0.0f);
		return width * scale;
	}

	float ItemWidth(const Item& item, const Texts& texts, float scale)
	{
		return TextWidth(Get(texts, item.label)) + (Size::kItemPadding * 2.0f + (item.colour ? Size::kSwatch * 1.5f : item.icon.empty() ? 0.0f : Size::kItemIcon * 1.35f)) * scale;
	}

	ImU32 Opaque(uint32_t rgb) { return IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 255); }
}

float City::Bar::StatusHeight(float scale) { return Size::kStatus * scale; }

float City::Bar::Height(float scale) { return (Size::kStatus + Size::kToolbarGap + Size::kTool + Size::kToolbarPadding * 2.0f) * scale; }

Click City::Bar::Draw(const Status& status, const Texts& texts, float scale, float reserved)
{
	const StyleScope style(scale);
	Click click;
	DrawStatus(status, texts, scale, click);
	DrawToolbar(status, texts, scale, reserved, click);
	return click;
}

bool City::Bar::DrawReturnButton(float scale)
{
	const StyleScope style(scale);
	const float size = Size::kReturn * scale;
	bool clicked = false;
	if (BeginAt("##SC4MosaicReturn", ImVec2(Size::kReturnLeft * scale, Size::kReturnTop * scale), ImVec2(size, size)))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const ImVec2 at = ImGui::GetWindowPos();
		const ImVec2 end(at.x + size, at.y + size);
		draw->AddRectFilled(at, end, Colour::kPanel);
		clicked = HotArea(draw, "return", at, end);
		draw->AddRect(at, end, Colour::kEdge);
		icons_.Draw(draw, "zones", ImVec2(at.x + size * 0.5f, at.y + size * 0.5f), size * 0.6f);
	}
	ImGui::End();
	return clicked;
}

void City::Bar::DrawStatus(const Status& status, const Texts& texts, float scale, Click& click)
{
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const float height = Size::kStatus * scale;
	if (BeginAt("##SC4MosaicStatus", ImVec2(0.0f, screen.y - height), ImVec2(screen.x, height)))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const float top = screen.y - height;
		const float middle = top + height * 0.5f;
		const float pad = Size::kPadding * scale;
		const float icon = Size::kStatusIcon * scale;
		draw->AddRectFilled(ImVec2(0.0f, top), screen, Colour::kStatus);
		draw->AddLine(ImVec2(0.0f, top), ImVec2(screen.x, top), Colour::kEdge);

		// Left: speed, date and city.
		float x = pad * 0.5f;
		const float speed = Size::kSpeed * scale;
		for (const SpeedButton& button : kSpeeds)
		{
			const bool active = button.speed == status.speed;
			if (active) draw->AddRectFilled(ImVec2(x, top), ImVec2(x + speed, screen.y), Colour::kOpen);
			if (HotArea(draw, button.icon, ImVec2(x, top), ImVec2(x + speed, screen.y))) click.action = { ActionKind::Command, button.command };
			icons_.Draw(draw, button.icon, ImVec2(x + speed * 0.5f, middle), icon, active ? 1.0f : 0.6f);
			x += speed;
		}
		x = TextAt(draw, x + pad, middle, Colour::kStrong, status.date);
		TextAt(draw, x + pad * 1.5f, middle, Colour::kAccent, status.cityName);

		// Right, from the edge: population, funds and balance, rating.
		x = screen.x - pad;
		const float populationEnd = x;
		x -= TextWidth(status.population);
		TextAt(draw, x, middle, Colour::kStrong, status.population);
		x -= icon + pad * 0.5f;
		const float populationStart = x - pad * 0.5f;
		if (HotArea(draw, "population", ImVec2(populationStart, top), ImVec2(populationEnd + pad * 0.5f, screen.y))) click.population = true;
		icons_.Draw(draw, "people", ImVec2(x + icon * 0.5f, middle), icon);

		const std::string balance = status.balance + " " + Get(texts, Text::MonthlyBalance);
		x = populationStart - pad - TextWidth(balance);
		TextAt(draw, x, middle, status.balanceIsNegative ? Colour::kBad : Colour::kGood, balance);
		x -= pad * 0.75f + TextWidth(status.funds);
		TextAt(draw, x, middle, status.fundsAreNegative ? Colour::kBad : Colour::kStrong, status.funds);
		x -= icon + pad * 0.5f;
		icons_.Draw(draw, "budget", ImVec2(x + icon * 0.5f, middle), icon);

		x -= pad * 1.5f + TextWidth(status.rating);
		TextAt(draw, x, middle, Colour::kStrong, status.rating);
		x -= icon + pad * 0.5f;
		icons_.Draw(draw, "mood", ImVec2(x + icon * 0.5f, middle), icon);

		// Middle: demand.
		const char* const letters[] = { "R", "C", "I" };
		const float step = (Size::kDemandBar + 34.0f) * scale;
		x = (screen.x - step * 3.0f) * 0.5f;
		for (std::size_t n = 0; n < 3; ++n, x += step)
		{
			TextAt(draw, x, middle, Colour::kDemands[n], letters[n]);
			DrawDemand(draw, status, n, x + 16.0f * scale, middle, scale);
			ImGui::SetCursorScreenPos(ImVec2(x, top));
			ImGui::InvisibleButton(letters[n], ImVec2(step - 8.0f * scale, height));
			if (ImGui::IsItemHovered()) Hint(std::string(letters[n]) + "  " + status.demands[n], x + step * 0.5f, top - 4.0f * scale, scale);
		}
	}
	ImGui::End();
}

void City::Bar::DrawToolbar(const Status& status, const Texts& texts, float scale, float reserved, Click& click)
{
	const std::span<const Tool> tools = Toolbar(status.founded);
	const bool openIsHere = std::any_of(tools.begin(), tools.end(), [&](const Tool& tool) { return &tool == open_; });
	if (!openIsHere) open_ = nullptr;

	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	// A narrow window gets smaller buttons rather than buttons outside of it.
	const float toolScale = std::min(scale, scale * screen.x / std::max(ToolbarWidth(tools, scale), 1.0f));
	const ImVec2 size(ToolbarWidth(tools, toolScale), (Size::kTool + Size::kToolbarPadding * 2.0f) * toolScale);
	const ImVec2 at((screen.x - size.x) * 0.5f, screen.y - (Size::kStatus + Size::kToolbarGap) * scale - size.y);
	toolbarRight_ = at.x + size.x;
	if (BeginAt("##SC4MosaicToolbar", at, size))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const float button = Size::kTool * toolScale;
		const float top = at.y + Size::kToolbarPadding * toolScale;
		draw->AddRectFilled(at, ImVec2(at.x + size.x, at.y + size.y), Colour::kPanel);
		draw->AddRect(at, ImVec2(at.x + size.x, at.y + size.y), Colour::kEdge);
		float x = at.x + Size::kToolbarPadding * toolScale;
		for (const Tool& tool : tools)
		{
			if (tool.startsGroup)
			{
				const float line = x + Size::kGroupSpace * 0.5f * toolScale;
				draw->AddLine(ImVec2(line, top + button * 0.15f), ImVec2(line, top + button * 0.85f), Colour::kLine);
				x += Size::kGroupSpace * toolScale;
			}
			const ImVec2 from(x, top), to(x + button, top + button);
			if (&tool == open_) draw->AddRectFilled(from, to, Colour::kOpen);
			if (HotArea(draw, tool.icon.data(), from, to))
			{
				if (tool.items.empty()) { click.action = tool.action; open_ = nullptr; }
				else open_ = &tool == open_ ? nullptr : &tool;
			}
			if (ImGui::IsItemHovered() && !open_) Hint(Get(texts, tool.label), x + button * 0.5f, at.y - 6.0f * scale, scale);
			icons_.Draw(draw, tool.icon, ImVec2(x + button * 0.5f, top + button * 0.5f), Size::kToolIcon * toolScale);
			x += button;
		}
	}
	ImGui::End();
	if (open_) DrawItems(texts, at.y - Size::kToolbarGap * scale, scale, reserved, click);
}

void City::Bar::DrawItems(const Texts& texts, float bottom, float scale, float reserved, Click& click)
{
	const float screen = ImGui::GetIO().DisplaySize.x;
	const float row = Size::kItem * scale;
	// In the middle of the screen, so what is taken at the right is missing at the left too.
	const float limit = std::min(screen * 0.9f, screen - reserved * 2.0f);
	// Count the rows first: the window needs its size before anything is drawn.
	float width = 0.0f, line = 0.0f;
	int rows = 1;
	for (const Item& item : open_->items)
	{
		const float needed = ItemWidth(item, texts, scale);
		if (line > 0.0f && line + needed > limit) { line = 0.0f; ++rows; }
		line += needed;
		width = std::max(width, line);
	}

	const ImVec2 size(width, row * static_cast<float>(rows + 1));
	const ImVec2 at((screen - width) * 0.5f, bottom - size.y);
	if (BeginAt("##SC4MosaicItems", at, size))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		draw->AddRectFilled(at, end, Colour::kPanel);
		draw->AddRect(at, end, Colour::kEdge);
		TextAt(draw, at.x + Size::kItemPadding * scale, at.y + row * 0.5f, Colour::kAccent, Get(texts, open_->label));
		draw->AddLine(ImVec2(at.x, at.y + row), ImVec2(end.x, at.y + row), Colour::kLine);

		float x = at.x, y = at.y + row;
		int number = 0;
		for (const Item& item : open_->items)
		{
			const float needed = ItemWidth(item, texts, scale);
			if (x > at.x && x - at.x + needed > limit) { x = at.x; y += row; }
			ImGui::PushID(number++);
			if (HotArea(draw, "item", ImVec2(x, y), ImVec2(x + needed, y + row))) click.action = item.action;
			ImGui::PopID();
			float text = x + Size::kItemPadding * scale;
			if (item.colour)
			{
				const float swatch = Size::kSwatch * scale;
				const float top = y + (row - swatch) * 0.5f;
				draw->AddRectFilled(ImVec2(text, top), ImVec2(text + swatch, top + swatch), Opaque(item.colour));
				text += swatch * 1.5f;
			}
			else if (!item.icon.empty())
			{
				const float icon = Size::kItemIcon * scale;
				icons_.Draw(draw, item.icon, ImVec2(text + icon * 0.5f, y + row * 0.5f), icon);
				text += icon * 1.35f;
			}
			TextAt(draw, text, y + row * 0.5f, Colour::kText, Get(texts, item.label));
			x += needed;
		}
	}
	ImGui::End();
	// A tool of the game's own menus is chosen there: its items here would be in the way.
	const ActionKind kind = click.action.kind;
	if (kind == ActionKind::Button || kind == ActionKind::Menu || kind == ActionKind::Original || kind == ActionKind::Catalogue)
		open_ = nullptr;
}
