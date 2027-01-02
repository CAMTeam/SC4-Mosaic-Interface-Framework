// The list of the data views in the game.
#pragma once
#include "dataviews/DataViewPanel.h"

namespace City { class GameInterface; }

namespace DataViews
{
	class Feature
	{
	public:
		// Call when a city opens or closes.
		void Reset();
		void Toggle() { panel_.Toggle(); }
		void Render(const City::Texts& texts, const City::Column& column, float scale);
		// Shows what the player chose on the city. Call outside of drawing.
		void Work(City::GameInterface& game);

	private:
		bool isMapOpen_ = false;
		bool togglesMap_ = false;
		Panel panel_;
		Data data_;
		bool isLoaded_ = false;
		uint32_t shown_ = 0;   // the data view of the game at the last look
	};
}
