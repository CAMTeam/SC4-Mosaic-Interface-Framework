// The window of the buildings in the game.
#pragma once
#include "catalogue/BuildingReader.h"
#include "catalogue/CataloguePanel.h"
#include "catalogue/IconTextures.h"

class cISC4City;

namespace Catalogue
{
	class Feature
	{
	public:
		explicit Feature(cIGZImGuiService& service) : textures_(service) {}

		// nullptr when no city is open.
		void SetCity(cISC4City* city);
		// Opens a category, or closes the window when it already shows it.
		void Toggle(Category category);
		void Close() { panel_.Close(); }
		// Returns the lot to place, 0 for none.
		uint32_t Render(const City::Texts& texts, const IconSet& icons, Population::NumberStyle style, float bottom, float scale);
		// Reads buildings and images. Call outside of drawing. `everythingUnlocked`: the cheat of the game is on.
		void Work(cISC4City& city, bool everythingUnlocked);
		// Asks the game again: the window can be older than the last building that was placed.
		bool MayPlace(cISC4City& city, uint32_t lot, bool everythingUnlocked);
		void Clear() { textures_.Clear(); }

	private:
		BuildingReader reader_;
		IconTextures textures_;
		Panel panel_;
		uint64_t nextUpdate_ = 0;
		bool started_ = false;
	};
}
