// The bars are drawn by hand on empty ImGui windows. ImGui has one style for every plugin of the player: nothing here
// changes it for good, every push has its pop.

#include "city/CityBar.h"
#include "core/Theme.h"

#include <algorithm>

namespace
{
	using namespace City;

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kTool = 48.0f;
		constexpr float kToolbarPadding = 4.0f;
		static_assert(kTool + kToolbarPadding * 2.0f == BarSize::kToolbar);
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

	bool BeginAt(const char* name, ImVec2 position, ImVec2 size, ImGuiWindowFlags flags = kWindowFlags)
	{
		ImGui::SetNextWindowPos(position);
		ImGui::SetNextWindowSize(size);
		return ImGui::Begin(name, nullptr, flags);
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
		if (ImGui::IsItemHovered()) draw->AddRectFilled(from, to, Theme::palette.hover);
		return clicked;
	}

	// A label beside the thing the mouse is on, from `edge` up, or down when the bar is at the top. ImGui's own tooltip would use the colours of other plugins.
	void Hint(const std::string& text, float x, float edge, bool isBelow, float scale)
	{
		ImDrawList* const draw = ImGui::GetForegroundDrawList();
		const ImVec2 pad(10.0f * scale, 5.0f * scale);
		const float width = TextWidth(text) + pad.x * 2.0f;
		const float left = std::clamp(x - width * 0.5f, 0.0f, std::max(ImGui::GetIO().DisplaySize.x - width, 0.0f));
		const float height = ImGui::GetTextLineHeight() + pad.y * 2.0f, top = isBelow ? edge : edge - height;
		const ImVec2 from(left, top), to(left + width, top + height);
		draw->AddRectFilled(from, to, Theme::palette.status);
		draw->AddRect(from, to, Theme::palette.edge);
		draw->AddText(ImVec2(from.x + pad.x, from.y + pad.y), Theme::palette.strong, text.c_str());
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
		draw->AddRectFilled(ImVec2(left, middle - half), ImVec2(left + width, middle + half), Theme::palette.line);
		draw->AddRectFilled(ImVec2(std::min(centre, end), middle - half), ImVec2(std::max(centre, end), middle + half), Theme::palette.demands[letter]);
		draw->AddLine(ImVec2(centre, middle - half * 1.6f), ImVec2(centre, middle + half * 1.6f), Theme::palette.text);
	}

	// Of the status bar, with a line beside the city.
	void DrawGround(ImDrawList* draw, const Box& place)
	{
		const float line = place.top <= 0.0f ? place.Bottom() - 1.0f : place.top;
		draw->AddRectFilled(ImVec2(place.left, place.top), ImVec2(place.Right(), place.Bottom()), Theme::palette.status);
		draw->AddLine(ImVec2(place.left, line), ImVec2(place.Right(), line), Theme::palette.edge);
	}

	float ItemWidth(const Item& item, const Texts& texts, float scale)
	{
		return TextWidth(Get(texts, item.label)) + (Size::kItemPadding * 2.0f + (item.colour ? Size::kSwatch * 1.5f : item.icon.empty() ? 0.0f : Size::kItemIcon * 1.35f)) * scale;
	}

	ImU32 Opaque(uint32_t rgb) { return IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 255); }
}

float City::Bar::ToolbarWidth(std::span<const Tool> tools, float scale)
{
	float width = Size::kToolbarPadding * 2.0f;
	for (const Tool& tool : tools) width += Size::kTool + (tool.startsGroup ? Size::kGroupSpace : 0.0f);
	return width * scale;
}

Click City::Bar::Draw(const Status& status, const Texts& texts, float scale, const Places& places)
{
	const StyleScope style(scale);
	Click click;
	DrawStatus(status, texts, scale, places.status, click);
	DrawToolbar(Toolbar(status.founded), {}, texts, scale, places, click);
	return click;
}

Click City::Bar::Draw(const RegionStatus& status, const Marks& marks, const Texts& texts, float scale, const Places& places)
{
	const StyleScope style(scale);
	Click click;
	DrawStatus(status, texts, scale, places.status);
	DrawToolbar(RegionToolbar(), marks, texts, scale, places, click);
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
		draw->AddRectFilled(at, end, Theme::palette.panel);
		clicked = HotArea(draw, "return", at, end);
		draw->AddRect(at, end, Theme::palette.edge);
		icons_.Draw(draw, "zones", ImVec2(at.x + size * 0.5f, at.y + size * 0.5f), size * 0.6f);
	}
	ImGui::End();
	return clicked;
}

void City::Bar::DrawStatus(const Status& status, const Texts& texts, float scale, const Box& place, Click& click)
{
	const float height = place.height;
	if (BeginAt("##SC4MosaicStatus", ImVec2(place.left, place.top), ImVec2(place.width, height)))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const float top = place.top, end = place.Bottom();
		const float middle = top + height * 0.5f;
		const float pad = Size::kPadding * scale;
		const float icon = Size::kStatusIcon * scale;
		DrawGround(draw, place);

		// Left: speed, date and city.
		float x = pad * 0.5f;
		const float speed = Size::kSpeed * scale;
		for (const SpeedButton& button : kSpeeds)
		{
			const bool active = button.speed == status.speed;
			if (active) draw->AddRectFilled(ImVec2(x, top), ImVec2(x + speed, end), Theme::palette.open);
			if (HotArea(draw, button.icon, ImVec2(x, top), ImVec2(x + speed, end))) click.action = { ActionKind::Command, button.command };
			icons_.Draw(draw, button.icon, ImVec2(x + speed * 0.5f, middle), icon, active ? 1.0f : 0.6f);
			x += speed;
		}
		x = TextAt(draw, x + pad, middle, Theme::palette.strong, status.date);
		TextAt(draw, x + pad * 1.5f, middle, Theme::palette.accent, status.cityName);

		// A new city has no numbers yet. The original does not show them to a god either.
		if (status.founded) DrawNumbers(status, texts, scale, place, click);
	}
	ImGui::End();
}

// The population, the money, the rating and the demand, inside the window of the status bar.
void City::Bar::DrawNumbers(const Status& status, const Texts& texts, float scale, const Box& place, Click& click)
{
	ImDrawList* const draw = ImGui::GetWindowDrawList();
	const float top = place.top, end = place.Bottom(), right = place.Right(), height = place.height;
	const bool isAtTop = top <= 0.0f;
	const float middle = top + height * 0.5f, pad = Size::kPadding * scale, icon = Size::kStatusIcon * scale;

	// Right, from the edge: population, funds and balance, rating.
	float x = right - pad;
	const float populationEnd = x;
	x -= TextWidth(status.population);
	TextAt(draw, x, middle, Theme::palette.strong, status.population);
	x -= icon + pad * 0.5f;
	const float populationStart = x - pad * 0.5f;
	if (HotArea(draw, "population", ImVec2(populationStart, top), ImVec2(populationEnd + pad * 0.5f, end))) click.population = true;
	icons_.Draw(draw, "people", ImVec2(x + icon * 0.5f, middle), icon);

	const std::string balance = status.balance + " " + Get(texts, Text::MonthlyBalance);
	x = populationStart - pad - TextWidth(balance);
	TextAt(draw, x, middle, status.balanceIsNegative ? Theme::palette.bad : Theme::palette.good, balance);
	x -= pad * 0.75f + TextWidth(status.funds);
	TextAt(draw, x, middle, status.fundsAreNegative ? Theme::palette.bad : Theme::palette.strong, status.funds);
	x -= icon + pad * 0.5f;
	icons_.Draw(draw, "budget", ImVec2(x + icon * 0.5f, middle), icon);

	x -= pad * 1.5f + TextWidth(status.rating);
	TextAt(draw, x, middle, Theme::palette.strong, status.rating);
	x -= icon + pad * 0.5f;
	icons_.Draw(draw, "mood", ImVec2(x + icon * 0.5f, middle), icon);

	// Middle: demand.
	const char* const letters[] = { "R", "C", "I" };
	const float step = (Size::kDemandBar + 34.0f) * scale;
	x = (right - step * 3.0f) * 0.5f;
	for (std::size_t n = 0; n < 3; ++n, x += step)
	{
		TextAt(draw, x, middle, Theme::palette.demands[n], letters[n]);
		DrawDemand(draw, status, n, x + 16.0f * scale, middle, scale);
		ImGui::SetCursorScreenPos(ImVec2(x, top));
		ImGui::InvisibleButton(letters[n], ImVec2(step - 8.0f * scale, height));
		if (ImGui::IsItemHovered()) Hint(std::string(letters[n]) + "  " + status.demands[n], x + step * 0.5f, isAtTop ? end + 4.0f * scale : top - 4.0f * scale, isAtTop, scale);
	}
}

void City::Bar::DrawStatus(const RegionStatus& status, const Texts& texts, float scale, const Box& place)
{
	if (BeginAt("##SC4MosaicStatus", ImVec2(place.left, place.top), ImVec2(place.width, place.height)))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const float middle = (place.top + place.Bottom()) * 0.5f, pad = Size::kPadding * scale, icon = Size::kStatusIcon * scale;
		const bool isAtTop = place.top <= 0.0f;
		DrawGround(draw, place);
		icons_.Draw(draw, "region", ImVec2(pad + icon * 0.5f, middle), icon);
		TextAt(draw, pad * 1.75f + icon, middle, Theme::palette.accent, status.name);

		// Right, from the edge, as in a city: the population, and what the cities have together.
		struct Value { const char* icon; const std::string& text; Text label; };
		const Value values[] = { { "people", status.population, Text::Residents }, { "zones", status.industrialJobs, Text::IndustrialJobs },
			{ "civic", status.commercialJobs, Text::CommercialJobs }, { "landmark", status.cities, Text::Cities } };
		float x = place.Right() - pad;
		for (const Value& value : values)
		{
			const float end = x;
			x -= TextWidth(value.text);
			TextAt(draw, x, middle, Theme::palette.strong, value.text);
			x -= icon + pad * 0.5f;
			icons_.Draw(draw, value.icon, ImVec2(x + icon * 0.5f, middle), icon);
			ImGui::SetCursorScreenPos(ImVec2(x, place.top));
			ImGui::InvisibleButton(value.icon, ImVec2(end - x, place.height));
			if (ImGui::IsItemHovered()) Hint(Get(texts, value.label), (x + end) * 0.5f, isAtTop ? place.Bottom() + 4.0f * scale : place.top - 4.0f * scale, isAtTop, scale);
			x -= pad * 1.5f;
		}
	}
	ImGui::End();
}

void City::Bar::DrawToolbar(std::span<const Tool> tools, const Marks& marks, const Texts& texts, float scale, const Places& places, Click& click)
{
	const bool openIsHere = std::any_of(tools.begin(), tools.end(), [&](const Tool& tool) { return &tool == open_; });
	if (!openIsHere) open_ = nullptr;

	const float toolScale = places.toolbar.height / BarSize::kToolbar;
	const ImVec2 at(places.toolbar.left, places.toolbar.top), size(places.toolbar.width, places.toolbar.height);
	if (BeginAt("##SC4MosaicToolbar", at, size))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const float button = Size::kTool * toolScale;
		const float top = at.y + Size::kToolbarPadding * toolScale;
		draw->AddRectFilled(at, ImVec2(at.x + size.x, at.y + size.y), Theme::palette.panel);
		draw->AddRect(at, ImVec2(at.x + size.x, at.y + size.y), Theme::palette.edge);
		float x = at.x + Size::kToolbarPadding * toolScale;
		for (const Tool& tool : tools)
		{
			if (tool.startsGroup)
			{
				const float line = x + Size::kGroupSpace * 0.5f * toolScale;
				draw->AddLine(ImVec2(line, top + button * 0.15f), ImVec2(line, top + button * 0.85f), Theme::palette.line);
				x += Size::kGroupSpace * toolScale;
			}
			const ImVec2 from(x, top), to(x + button, top + button);
			const auto isIn = [&tool](const std::vector<uint32_t>& ids) { return tool.items.empty() && std::find(ids.begin(), ids.end(), tool.action.id) != ids.end(); };
			const bool isUsable = !isIn(marks.unusable);
			if (&tool == open_ || isIn(marks.on)) draw->AddRectFilled(from, to, Theme::palette.open);
			if (HotArea(draw, tool.icon.data(), from, to) && isUsable)
			{
				if (tool.items.empty()) { click.action = tool.action; open_ = nullptr; }
				else open_ = &tool == open_ ? nullptr : &tool;
			}
			if (ImGui::IsItemHovered() && !open_) Hint(Get(texts, tool.label), x + button * 0.5f, places.items.hangs ? places.items.top : places.items.bottom, places.items.hangs, scale);
			icons_.Draw(draw, tool.icon, ImVec2(x + button * 0.5f, top + button * 0.5f), Size::kToolIcon * toolScale, isUsable ? 1.0f : 0.35f);
			x += button;
		}
	}
	ImGui::End();
	if (open_) DrawItems(texts, scale, places.items, click);
	shown_ = open_;
}

void City::Bar::DrawItems(const Texts& texts, float scale, const Room& room, Click& click)
{
	const float row = Size::kItem * scale;
	const float limit = std::min(ImGui::GetIO().DisplaySize.x * 0.9f, room.right - room.left);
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

	const Box place = room.Place(width, row * static_cast<float>(rows + 1));
	const ImVec2 at(place.left, place.top), size(place.width, place.height);
	// Under a toolbar at the top there can be other windows: the menu lies over them.
	if (room.hangs && open_ != shown_) ImGui::SetNextWindowFocus();
	if (BeginAt("##SC4MosaicItems", at, size, room.hangs ? kWindowFlags & ~ImGuiWindowFlags_NoBringToFrontOnFocus : kWindowFlags))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		draw->AddRectFilled(at, end, room.hangs ? Theme::Opaque(Theme::palette.panel) : Theme::palette.panel);
		draw->AddRect(at, end, Theme::palette.edge);
		TextAt(draw, at.x + Size::kItemPadding * scale, at.y + row * 0.5f, Theme::palette.accent, Get(texts, open_->label));
		draw->AddLine(ImVec2(at.x, at.y + row), ImVec2(end.x, at.y + row), Theme::palette.line);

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
			TextAt(draw, text, y + row * 0.5f, Theme::palette.text, Get(texts, item.label));
			x += needed;
		}
	}
	ImGui::End();
	// What opens somewhere else: the items here would be in the way.
	const ActionKind kind = click.action.kind;
	if (kind == ActionKind::Button || kind == ActionKind::Original || kind == ActionKind::Catalogue || kind == ActionKind::Settings || kind == ActionKind::Region)
		open_ = nullptr;
}
