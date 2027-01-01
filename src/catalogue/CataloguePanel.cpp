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
		constexpr float kWidth = 940.0f;
		constexpr float kHeight = 440.0f;
		constexpr float kHeader = 44.0f;
		constexpr float kCategories = 210.0f;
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
			ImGui::PushStyleColor(ImGuiCol_Text, Theme::kStrong);
			ImGui::PushStyleColor(ImGuiCol_TextDisabled, Theme::kQuiet);
			ImGui::PushStyleColor(ImGuiCol_FrameBg, Theme::kCard);
			ImGui::PushStyleColor(ImGuiCol_Border, Theme::kEdge);
			ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(0, 0, 0, 0));
			ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, IM_COL32(0, 0, 0, 0));
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, Theme::kEdge);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, Theme::kQuiet);
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, Theme::kAccent);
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

	std::string Price(const Building& building, const City::Texts& texts, Population::NumberStyle style)
	{
		if (building.availability == Availability::NotYet) return Get(texts, Text::NotAvailable);
		if (building.availability == Availability::AlreadyBuilt) return Get(texts, Text::AlreadyBuilt);
		return "\xC2\xA7" + Population::FormatNumber(building.cost, style);
	}

	void DrawDescription(const Building& building, float scale)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Size::kPadding * scale, Size::kPadding * scale));
		ImGui::PushStyleColor(ImGuiCol_PopupBg, Theme::kHeader);
		if (ImGui::BeginTooltip())
		{
			ImGui::PushTextWrapPos(380.0f * scale);
			ImGui::TextUnformatted(building.name.c_str());
			ImGui::PushStyleColor(ImGuiCol_Text, Theme::kText);
			ImGui::TextUnformatted(building.description.c_str());
			ImGui::PopStyleColor();
			ImGui::PopTextWrapPos();
			ImGui::EndTooltip();
		}
		ImGui::PopStyleColor();
		ImGui::PopStyleVar();
	}

	// One building. True when the player chose it.
	bool DrawCard(const Building& building, const Panel::Picture& picture, const City::Texts& texts, const IconSet& icons,
		Population::NumberStyle style, ImVec2 from, ImVec2 to, float scale)
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const bool available = building.availability == Availability::Available;
		draw->AddRectFilled(from, to, Theme::kCard);
		const bool clicked = Theme::HotArea(draw, "card", from, to);
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) DrawDescription(building, scale);

		const float size = Size::kPicture * scale;
		const float margin = (to.y - from.y - size) * 0.5f;
		const ImVec2 corner(from.x + margin, from.y + margin);
		const ImVec2 end(corner.x + size, corner.y + size);
		if (picture.id) draw->AddImage(picture.id, corner, end, picture.from, picture.to, available ? IM_COL32_WHITE : IM_COL32(255, 255, 255, 90));
		else icons.Draw(draw, "civic", ImVec2((corner.x + end.x) * 0.5f, (corner.y + end.y) * 0.5f), size * 0.6f, 0.4f);

		const float left = end.x + margin;
		const float width = to.x - left - margin;
		const float smaller = Size::kSmallText * scale;
		const float line = smaller * 1.2f;
		const float top = from.y + 4.0f * scale;
		draw->PushClipRect(ImVec2(left, top), ImVec2(to.x - margin * 0.5f, top + smaller * 2.0f), true);   // two lines
		draw->AddText(nullptr, smaller, ImVec2(left, top), available ? Theme::kStrong : Theme::kQuiet,
			building.name.c_str(), nullptr, width);
		draw->PopClipRect();
		draw->AddText(nullptr, smaller, ImVec2(left, to.y - line - 2.0f * scale), available ? Theme::kAccent : Theme::kQuiet,
			Price(building, texts, style).c_str());
		return clicked && available;
	}
}

void Catalogue::Panel::Open(Category category)
{
	open_ = true;
	category_ = category;
	search_.fill('\0');
	// Only here the player surely wants to type: with the focus in the search, the keys of the game do not work.
	focusSearch_ = category == Category::All;
	stale_ = true;
}

uint32_t Catalogue::Panel::Draw(std::span<const Building> buildings, bool complete, const City::Texts& texts, const IconSet& icons,
	const PictureOf& pictureOf, Population::NumberStyle style, float bottom, float scale)
{
	if (!open_) return 0;
	if (stale_)
	{
		found_ = Find(buildings, category_, search_.data());
		stale_ = false;
	}
	const StyleScope scope(scale);
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const ImVec2 size(std::min(Size::kWidth * scale, screen.x), std::min(Size::kHeight * scale, bottom));
	const ImVec2 at((screen.x - size.x) * 0.5f, bottom - size.y);
	uint32_t chosen = 0;
	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(size);
	if (ImGui::Begin("##SC4MosaicBuildings", nullptr, kWindowFlags))
	{
		ImDrawList* const draw = ImGui::GetWindowDrawList();
		const ImVec2 end(at.x + size.x, at.y + size.y);
		const float header = Size::kHeader * scale;
		const float categories = Size::kCategories * scale;
		draw->AddRectFilled(at, end, Theme::kPanel);
		draw->AddRectFilled(at, ImVec2(end.x, at.y + header), Theme::kHeader);
		draw->AddRect(at, end, Theme::kEdge);
		DrawHeader(texts, at, size.x, scale);
		DrawCategories(texts, icons, ImVec2(at.x, at.y + header), size.y - header, scale);
		chosen = DrawBuildings(buildings, complete, texts, icons, pictureOf, style, ImVec2(at.x + categories, at.y + header),
			ImVec2(size.x - categories, size.y - header), scale);
	}
	ImGui::End();
	return chosen;
}

void Catalogue::Panel::DrawHeader(const City::Texts& texts, ImVec2 at, float width, float scale)
{
	ImDrawList* const draw = ImGui::GetWindowDrawList();
	const float header = Size::kHeader * scale;
	const float middle = at.y + header * 0.5f;
	Theme::TextAt(draw, at.x + Size::kPadding * scale, middle, Theme::kAccent, Get(texts, Text::Civic));

	const ImVec2 cross(at.x + width - header, at.y);
	if (Theme::HotArea(draw, "close", cross, ImVec2(at.x + width, at.y + header))) Close();
	Theme::Cross(draw, ImVec2(cross.x + header * 0.5f, middle), header * 0.15f, scale);

	ImGui::SetCursorScreenPos(ImVec2(cross.x - (Size::kSearch + Size::kPadding) * scale, middle - ImGui::GetFrameHeight() * 0.5f));
	ImGui::SetNextItemWidth(Size::kSearch * scale);
	if (focusSearch_) ImGui::SetKeyboardFocusHere();
	focusSearch_ = false;
	if (ImGui::InputTextWithHint("##search", Get(texts, Text::Search).c_str(), search_.data(), search_.size())) stale_ = true;
}

void Catalogue::Panel::DrawCategories(const City::Texts& texts, const IconSet& icons, ImVec2 at, float height, float scale)
{
	ImDrawList* const draw = ImGui::GetWindowDrawList();
	const float width = Size::kCategories * scale;
	const float row = height / static_cast<float>(Categories().size());
	draw->AddLine(ImVec2(at.x + width, at.y), ImVec2(at.x + width, at.y + height), Theme::kLine);
	float y = at.y;
	for (const CategoryInfo& info : Categories())
	{
		const ImVec2 from(at.x, y), to(at.x + width, y + row);
		if (info.category == category_) draw->AddRectFilled(from, to, Theme::kOpen);
		ImGui::PushID(static_cast<int>(info.category));
		if (Theme::HotArea(draw, "category", from, to)) { category_ = info.category; stale_ = true; }
		ImGui::PopID();
		const float icon = std::min(Size::kIcon * scale, row * 0.8f);
		icons.Draw(draw, info.icon, ImVec2(at.x + Size::kPadding * scale + icon * 0.5f, y + row * 0.5f), icon);
		Theme::TextAt(draw, at.x + Size::kPadding * 1.8f * scale + icon, y + row * 0.5f, Theme::kText, Get(texts, info.label));
		y += row;
	}
}

uint32_t Catalogue::Panel::DrawBuildings(std::span<const Building> buildings, bool complete, const City::Texts& texts, const IconSet& icons,
	const PictureOf& pictureOf, Population::NumberStyle style, ImVec2 at, ImVec2 size, float scale)
{
	uint32_t chosen = 0;
	ImGui::SetCursorScreenPos(at);
	// Every category and search has its own scroll position, so a new one starts at the top.
	ImGui::PushID(static_cast<int>(category_));
	ImGui::PushID(search_.data());
	if (ImGui::BeginChild("buildings", size, ImGuiChildFlags_None, ImGuiWindowFlags_NoNav))
	{
		const float gap = Size::kGap * scale;
		const float height = Size::kCardHeight * scale;
		const float usable = size.x - gap - ImGui::GetStyle().ScrollbarSize;
		const float width = usable / static_cast<float>(Size::kColumns) - gap;
		if (found_.empty())
			Theme::TextAt(ImGui::GetWindowDrawList(), at.x + Size::kPadding * scale, at.y + height * 0.5f, Theme::kQuiet,
				Get(texts, complete ? Text::NothingFound : Text::Loading));

		const int rows = (static_cast<int>(found_.size()) + Size::kColumns - 1) / Size::kColumns;
		ImGuiListClipper clipper;
		clipper.Begin(rows, height + gap);
		while (clipper.Step())
			for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
			{
				const ImVec2 origin = ImGui::GetCursorScreenPos();
				for (int column = 0; column < Size::kColumns; ++column)
				{
					const std::size_t index = static_cast<std::size_t>(row * Size::kColumns + column);
					if (index >= found_.size() || found_[index] >= buildings.size()) break;
					const Building& building = buildings[found_[index]];
					const ImVec2 from(origin.x + gap + static_cast<float>(column) * (width + gap), origin.y + gap);
					ImGui::PushID(static_cast<int>(index));
					if (DrawCard(building, pictureOf(building.icon), texts, icons, style, from, ImVec2(from.x + width, from.y + height), scale))
						chosen = building.lot;
					ImGui::PopID();
				}
				ImGui::SetCursorScreenPos(origin);
				ImGui::Dummy(ImVec2(1.0f, height + gap));
			}
	}
	ImGui::EndChild();
	ImGui::PopID();
	ImGui::PopID();
	return chosen;
}
