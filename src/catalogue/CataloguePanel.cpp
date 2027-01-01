#include "catalogue/CataloguePanel.h"
#include "core/Theme.h"

namespace
{
	using namespace Catalogue;
	using City::Get;
	using City::Text;

	// Sizes at scale 1, for a game window 1080 pixels high.
	namespace Size
	{
		constexpr float kWidth = 860.0f;     // leaves room for the map at 1280x1024
		constexpr float kHeight = 476.0f;
		constexpr float kHeader = 44.0f;
		constexpr float kPath = 34.0f;
		constexpr float kCategories = 210.0f;
		constexpr float kLargestCategory = 36.0f;
		constexpr float kSearch = 300.0f;
		constexpr float kCardHeight = 62.0f;
		constexpr float kGap = 6.0f;
		constexpr float kPicture = 44.0f;   // the size of the game's own icons
		constexpr float kText = 17.0f;
		constexpr float kSmallText = 15.0f;
		constexpr float kPadding = 12.0f;
		constexpr float kIcon = 22.0f;
		constexpr int kColumns = 3;
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

	// What the search box and the scroll bar take from ImGui's style, which other plugins share.
	class StyleScope
	{
	public:
		explicit StyleScope(float scale)
		{
			ImGui::PushFont(nullptr, Size::kText * scale);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f * scale);
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f * scale, 4.0f * scale));
			ImGui::PushStyleColor(ImGuiCol_Text, Theme::palette.strong);
			ImGui::PushStyleColor(ImGuiCol_TextDisabled, Theme::palette.quiet);
			ImGui::PushStyleColor(ImGuiCol_FrameBg, Theme::palette.card);
			ImGui::PushStyleColor(ImGuiCol_Border, Theme::palette.edge);
			ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::kNothing);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, Theme::kNothing);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, Theme::palette.edge);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, Theme::palette.quiet);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, Theme::palette.accent);
		}
		~StyleScope()
		{
			ImGui::PopStyleColor(9);
			ImGui::PopStyleVar(9);
			ImGui::PopFont();
		}
		StyleScope(const StyleScope&) = delete;
		StyleScope& operator=(const StyleScope&) = delete;
	};

	std::string Price(const Item& item, const City::Texts& texts, Population::NumberStyle style)
	{
		if (item.availability == Availability::AlreadyBuilt) return Get(texts, Text::AlreadyBuilt);
		if (item.availability == Availability::LimitReached) return Get(texts, Text::LimitReached);
		if (item.availability != Availability::Available) return Get(texts, Text::NotAvailable);
		// The price of a network depends on its length, that of a plant on the brush.
		return item.use == Use::Building ? "\xC2\xA7" + Population::FormatNumber(item.cost, style) : std::string();
	}

	void DrawDescription(const std::string& name, const std::string& description, float scale)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Size::kPadding * scale, Size::kPadding * scale));
		ImGui::PushStyleColor(ImGuiCol_PopupBg, Theme::palette.header);
		if (ImGui::BeginTooltip())
		{
			ImGui::PushTextWrapPos(380.0f * scale);
			ImGui::TextUnformatted(name.c_str());
			ImGui::PushStyleColor(ImGuiCol_Text, Theme::palette.text);
			ImGui::TextUnformatted(description.c_str());
			ImGui::PopStyleColor();
			ImGui::PopTextWrapPos();
			ImGui::EndTooltip();
		}
		ImGui::PopStyleColor();
		ImGui::PopStyleVar();
	}

	struct Card
	{
		const std::string& name;
		const std::string& description;
		std::string note;              // the line at the bottom
		ImTextureID picture;
		std::string_view placeholder;  // the icon without a picture
		bool isSubmenu;
		bool enabled;
	};

	// True when the player chose it.
	bool DrawCard(const Card& card, const IconSet& icons, ImVec2 from, ImVec2 to, float scale)
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		draw->AddRectFilled(from, to, card.isSubmenu ? Theme::palette.folder : Theme::palette.card);
		const bool clicked = Theme::HotArea(draw, "card", from, to);
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) DrawDescription(card.name, card.description, scale);

		const float size = Size::kPicture * scale;
		const float margin = (to.y - from.y - size) * 0.5f;
		const ImVec2 corner(from.x + margin, from.y + margin);
		const ImVec2 end(corner.x + size, corner.y + size);
		if (card.picture)
			draw->AddImage(card.picture, corner, end, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), card.enabled ? Theme::kWholePicture : Theme::kFadedPicture);
		else icons.Draw(draw, card.placeholder, ImVec2((corner.x + end.x) * 0.5f, (corner.y + end.y) * 0.5f), size * 0.6f, 0.4f);

		const float left = end.x + margin;
		const float width = to.x - left - margin;
		const float smaller = Size::kSmallText * scale;
		const float top = from.y + 4.0f * scale;
		draw->PushClipRect(ImVec2(left, top), ImVec2(to.x - margin * 0.5f, top + smaller * (card.note.empty() ? 3.0f : 2.0f)), true);   // whole lines
		draw->AddText(nullptr, smaller, ImVec2(left, top), card.enabled ? Theme::palette.strong : Theme::palette.quiet, card.name.c_str(), nullptr, width);
		draw->PopClipRect();
		draw->AddText(nullptr, smaller, ImVec2(left, to.y - smaller * 1.2f - 2.0f * scale), card.enabled ? Theme::palette.accent : Theme::palette.quiet, card.note.c_str());
		if (card.isSubmenu) Theme::Chevron(draw, ImVec2(to.x - margin, to.y - margin), 5.0f * scale, scale);
		return clicked && card.enabled;
	}

	std::string_view IconOf(Use use)
	{
		switch (use)
		{
		case Use::Network: return "roads";
		case Use::Plant: return "plants";
		case Use::Terrain: return "raise";
		case Use::Disaster: return "disasters";
		default: return "civic";
		}
	}

	City::Text LabelOf(Category category) { return InfoOf(category).label; }
}

void Catalogue::Panel::Open(Category category)
{
	open_ = true;
	search_.fill('\0');
	Show(category, 0);
}

void Catalogue::Panel::Show(Category category, uint32_t submenu)
{
	category_ = category;
	submenu_ = submenu;
	stale_ = scrollToTop_ = true;
}

std::optional<Catalogue::Panel::Choice> Catalogue::Panel::Draw(const Content& content, bool complete, const City::Texts& texts, const IconSet& icons,
	const PictureOf& pictureOf, Population::NumberStyle style, float reserved, float bottom, float scale)
{
	if (!open_) return std::nullopt;
	if (stale_)
	{
		found_ = Find(content, category_, submenu_, search_.data());
		stale_ = false;
	}
	const StyleScope scope(scale);
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const ImVec2 size(std::min(Size::kWidth * scale, screen.x - reserved * 2.0f), std::min(Size::kHeight * scale, bottom));
	const ImVec2 at((screen.x - size.x) * 0.5f, bottom - size.y);
	std::optional<Choice> chosen;
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin("##SC4MosaicBuildings", nullptr, kWindowFlags))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		const float header = Size::kHeader * scale;
		const float categories = Size::kCategories * scale;
		draw->AddRectFilled(at, end, Theme::palette.panel);
		draw->AddRectFilled(at, ImVec2(end.x, at.y + header), Theme::palette.header);
		draw->AddRect(at, end, Theme::palette.edge);
		DrawHeader(texts, at, size.x, scale);
		DrawCategories(texts, icons, ImVec2(at.x, at.y + header), size.y - header, scale);
		const ImVec2 inside(at.x + categories, at.y + header);
		const float path = DrawPath(content, texts, inside, size.x - categories, scale);
		chosen = DrawContent(content, complete, texts, icons, pictureOf, style, ImVec2(inside.x, inside.y + path),
			ImVec2(size.x - categories, size.y - header - path), scale);
	}
	ImGui::End();
	return chosen;
}

void Catalogue::Panel::DrawHeader(const City::Texts& texts, ImVec2 at, float width, float scale)
{
	ImDrawList* const draw = ImGui::GetWindowDrawList();
	const float header = Size::kHeader * scale;
	const float middle = at.y + header * 0.5f;
	Theme::TextAt(draw, at.x + Size::kPadding * scale, middle, Theme::palette.accent, Get(texts, TitleOf(InfoOf(category_).shelf)));

	const ImVec2 cross(at.x + width - header, at.y);
	if (Theme::HotArea(draw, "close", cross, ImVec2(at.x + width, at.y + header))) Close();
	Theme::Cross(draw, ImVec2(cross.x + header * 0.5f, middle), header * 0.15f, scale);

	ImGui::SetCursorScreenPos(ImVec2(cross.x - (Size::kSearch + Size::kPadding) * scale, middle - ImGui::GetFrameHeight() * 0.5f));
	ImGui::SetNextItemWidth(Size::kSearch * scale);
	if (ImGui::InputTextWithHint("##search", Get(texts, Text::Search).c_str(), search_.data(), search_.size())) stale_ = scrollToTop_ = true;
}

void Catalogue::Panel::DrawCategories(const City::Texts& texts, const IconSet& icons, ImVec2 at, float height, float scale)
{
	ImDrawList* const draw = ImGui::GetWindowDrawList();
	const float width = Size::kCategories * scale;
	const Shelf shelf = InfoOf(category_).shelf;
	const auto count = std::count_if(Categories().begin(), Categories().end(), [&](const CategoryInfo& info) { return info.shelf == shelf; });
	const float row = std::min(height / static_cast<float>(count), Size::kLargestCategory * scale);
	draw->AddLine(ImVec2(at.x + width, at.y), ImVec2(at.x + width, at.y + height), Theme::palette.line);
	float y = at.y;
	for (const CategoryInfo& info : Categories())
	{
		if (info.shelf != shelf) continue;
		const ImVec2 from(at.x, y), to(at.x + width, y + row);
		if (info.category == category_) draw->AddRectFilled(from, to, Theme::palette.open);
		ImGui::PushID(static_cast<int>(info.category));
		if (Theme::HotArea(draw, "category", from, to)) Show(info.category, 0);
		ImGui::PopID();
		const float icon = std::min(Size::kIcon * scale, row * 0.8f);
		icons.Draw(draw, info.icon, ImVec2(at.x + Size::kPadding * scale + icon * 0.5f, y + row * 0.5f), icon);
		Theme::TextAt(draw, at.x + Size::kPadding * 1.8f * scale + icon, y + row * 0.5f, Theme::palette.text, Get(texts, info.label));
		y += row;
	}
}

float Catalogue::Panel::DrawPath(const Content& content, const City::Texts& texts, ImVec2 at, float width, float scale)
{
	if (submenu_ == 0) return 0.0f;
	// From the submenu up to the category.
	std::vector<const Submenu*> path;
	for (const Submenu* menu = content.submenus.Find(submenu_); menu && path.size() < content.submenus.Size(); menu = content.submenus.Find(menu->parent))
		path.insert(path.begin(), menu);

	// A long path loses its first submenus: where the player is must stay visible.
	const auto widthOf = [&](const std::string& name) { return ImGui::CalcTextSize(name.c_str()).x + Size::kPadding * 2.0f * scale; };
	float needed = widthOf(Get(texts, LabelOf(category_)));
	for (const Submenu* const menu : path) needed += widthOf(menu->name);
	for (; needed > width && path.size() > 1; path.erase(path.begin())) needed -= widthOf(path.front()->name);

	ImDrawList* const draw = ImGui::GetWindowDrawList();
	const float height = Size::kPath * scale;
	const float middle = at.y + height * 0.5f;
	float x = at.x;
	const auto step = [&](const std::string& name, uint32_t submenu, bool isLast)
	{
		const float step = widthOf(name);
		ImGui::PushID(static_cast<int>(submenu));
		if (Theme::HotArea(draw, "step", ImVec2(x, at.y), ImVec2(x + step, at.y + height)) && !isLast) Show(category_, submenu);
		ImGui::PopID();
		Theme::TextAt(draw, x + Size::kPadding * scale, middle, isLast ? Theme::palette.strong : Theme::palette.accent, name);
		x += step;
		if (!isLast) Theme::Chevron(draw, ImVec2(x, middle), 4.0f * scale, scale);
	};
	step(Get(texts, LabelOf(category_)), 0, false);
	for (const Submenu* const menu : path) step(menu->name, menu->id, menu == path.back());
	draw->AddLine(ImVec2(at.x, at.y + height), ImVec2(at.x + width, at.y + height), Theme::palette.line);
	return height;
}

std::optional<Catalogue::Panel::Choice> Catalogue::Panel::DrawContent(const Content& content, bool complete, const City::Texts& texts,
	const IconSet& icons, const PictureOf& pictureOf, Population::NumberStyle style, ImVec2 at, ImVec2 size, float scale)
{
	std::optional<Choice> chosen;
	uint32_t opened = 0;
	// Submenus first, then items.
	const std::size_t submenus = found_.submenus.size();
	const std::size_t cards = submenus + found_.items.size();
	const auto drawCard = [&](std::size_t index, ImVec2 from, ImVec2 to)
	{
		if (index < submenus)
		{
			const Submenu& menu = *found_.submenus[index];
			if (DrawCard({ menu.name, menu.description, {}, pictureOf(menu.icon), "civic", true, true }, icons, from, to, scale)) opened = menu.id;
			return;
		}
		const Item& item = content.items[found_.items[index - submenus]];
		if (DrawCard({ item.name, item.description, Price(item, texts, style), pictureOf(item.icon), IconOf(item.use), false,
			item.availability == Availability::Available }, icons, from, to, scale)) chosen = Choice{ item.use, item.id };
	};

	ImGui::SetCursorScreenPos(at);
	if (scrollToTop_) ImGui::SetNextWindowScroll(ImVec2(0.0f, 0.0f));
	scrollToTop_ = false;
	if (ImGui::BeginChild("buildings", size, ImGuiChildFlags_None, ImGuiWindowFlags_NoNav))
	{
		const float gap = Size::kGap * scale;
		const float height = Size::kCardHeight * scale;
		const float usable = size.x - gap - ImGui::GetStyle().ScrollbarSize;
		const float width = usable / static_cast<float>(Size::kColumns) - gap;
		if (cards == 0)
			Theme::TextAt(ImGui::GetWindowDrawList(), at.x + Size::kPadding * scale, at.y + height * 0.5f, Theme::palette.quiet,
				Get(texts, complete ? Text::NothingFound : Text::Loading));

		const int rows = (static_cast<int>(cards) + Size::kColumns - 1) / Size::kColumns;
		ImGuiListClipper clipper;
		clipper.Begin(rows, height + gap);
		while (clipper.Step())
			for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
			{
				const ImVec2 origin = ImGui::GetCursorScreenPos();
				for (int column = 0; column < Size::kColumns; ++column)
				{
					const std::size_t index = static_cast<std::size_t>(row * Size::kColumns + column);
					if (index >= cards) break;
					const ImVec2 from(origin.x + gap + static_cast<float>(column) * (width + gap), origin.y + gap);
					ImGui::PushID(static_cast<int>(index));
					drawCard(index, from, ImVec2(from.x + width, from.y + height));
					ImGui::PopID();
				}
				ImGui::SetCursorScreenPos(origin);
				ImGui::Dummy(ImVec2(1.0f, height + gap));
			}
	}
	ImGui::EndChild();
	if (opened != 0) Show(category_, opened);
	return chosen;
}
