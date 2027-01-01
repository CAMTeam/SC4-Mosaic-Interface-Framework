// Draws the window of the buildings with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "catalogue/CatalogueModel.h"
#include "icons/IconSet.h"
#include "population/PopulationModel.h"

#include <array>
#include <functional>

namespace Catalogue
{
	class Panel
	{
	public:
		// The texture of a building's icon, with the part to draw. Without an id a placeholder is drawn.
		struct Picture
		{
			ImTextureID id = {};
			ImVec2 from = ImVec2(0.0f, 0.0f);
			ImVec2 to = ImVec2(1.0f, 1.0f);
		};
		using PictureOf = std::function<Picture(uint32_t icon)>;

		void Open(Category category);
		void Close() { open_ = false; }
		bool IsOpen() const { return open_; }
		Category Shown() const { return category_; }

		// `bottom`: the window ends above it. `complete`: false while the buildings are still being read.
		// Returns the lot to place, 0 for none.
		uint32_t Draw(std::span<const Building> buildings, bool complete, const City::Texts& texts, const IconSet& icons,
			const PictureOf& pictureOf, Population::NumberStyle style, float bottom, float scale);
		// Call when the buildings change.
		void Invalidate() { stale_ = true; }

	private:
		void DrawHeader(const City::Texts& texts, ImVec2 at, float width, float scale);
		void DrawCategories(const City::Texts& texts, const IconSet& icons, ImVec2 at, float height, float scale);
		uint32_t DrawBuildings(std::span<const Building> buildings, bool complete, const City::Texts& texts, const IconSet& icons,
			const PictureOf& pictureOf, Population::NumberStyle style, ImVec2 at, ImVec2 size, float scale);

		bool open_ = false;
		bool stale_ = true;
		bool focusSearch_ = false;
		Category category_ = Category::All;
		std::array<char, 96> search_{};
		std::vector<std::size_t> found_;
	};
}
