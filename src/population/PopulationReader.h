// Reads the numbers of the population panel from the open city.
#pragma once
#include "population/PopulationModel.h"
#include "cIGZDate.h"
#include "cRZAutoRefCount.h"

class cISC4City;
class cISC4HistoryWarehouse;

namespace Population
{
	class Reader
	{
	public:
		// False when the city is not ready.
		bool Read(cISC4City& city, Data& data);

	private:
		std::optional<float> ReadHistory(cISC4HistoryWarehouse& history, cIGZDate& today, uint32_t series, int32_t daysAgo);

		cRZAutoRefCount<cIGZDate> day_;   // a date of our own to count back with
	};

	// The panel's texts in the language of the game.
	Texts LoadTexts();
}
