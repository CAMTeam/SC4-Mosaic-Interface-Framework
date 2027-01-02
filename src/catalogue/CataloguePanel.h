// Draws the window of the buildings, networks and plants with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "catalogue/CatalogueModel.h"
#include "city/Places.h"
#include "icons/IconSet.h"
#include "population/PopulationModel.h"

#include <array>
#include <functional>
#include <optional>

namespace Catalogue
{
	class Panel
	{
	public:
		// What the player chose.
		struct Choice
		{
			Use use;
			uint32_t id;
		};
		// The texture of an icon of the game. Without one a placeholder is drawn.
		using PictureOf = std::function<ImTextureID(uint32_t icon)>;

		void Open(Category category);
		void Close() { open_ = false; }
		bool IsOpen() const { return open_; }
		Category Shown() const { return category_; }

		// `reserved`: what the small map takes at the right. `bottom`: the window ends above it. `complete`: false while the content is still being read.
		std::optional<Choice> Draw(const Content& content, bool complete, const City::Texts& texts, const IconSet& icons,
			const PictureOf& pictureOf, Population::NumberStyle style, const City::Room& room, float scale);
		// Call when the content changes.
		void Invalidate() { stale_ = true; }

	private:
		void DrawHeader(const City::Texts& texts, ImVec2 at, float width, float scale);
		void Show(Category category, uint32_t submenu);
		void DrawCategories(const City::Texts& texts, const IconSet& icons, ImVec2 at, float height, float scale);
		// Where the player is inside the submenus. Returns its height.
		float DrawPath(const Content& content, const City::Texts& texts, ImVec2 at, float width, float scale);
		std::optional<Choice> DrawContent(const Content& content, bool complete, const City::Texts& texts, const IconSet& icons,
			const PictureOf& pictureOf, Population::NumberStyle style, ImVec2 at, ImVec2 size, float scale);

		bool open_ = false;
		bool stale_ = true;
		bool scrollToTop_ = false;
		Category category_ = Category::All;
		uint32_t submenu_ = 0;            // 0: the category itself
		std::array<char, 96> search_{};
		Found found_;
	};
}
