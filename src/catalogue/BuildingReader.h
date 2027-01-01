// Reads the buildings the player can place, a part at a time: with many plugins there are tens of thousands of types.
#pragma once
#include "catalogue/CatalogueModel.h"

#include <cstdint>
#include <vector>

class cISC4City;
class cISCPropertyHolder;

namespace Catalogue
{
	class BuildingReader
	{
	public:
		void Start(cISC4City& city);
		void Stop();
		bool IsComplete() const { return complete_; }

		// Reads for about this many milliseconds. True when buildings were added.
		bool Advance(cISC4City& city, uint32_t milliseconds);
		// Looks again which rewards are available. True when something changed.
		bool UpdateAvailability(cISC4City& city);

		const std::vector<Building>& Buildings() const { return buildings_; }

	private:
		// A building that the game allows only under a condition, or only once.
		struct Condition
		{
			std::size_t building;     // index in buildings_
			uint32_t onlyOnce;        // 0: no limit
			bool needsToBeEarned;
		};

		void ReadBuilding(cISC4City& city, uint32_t type);
		bool UpdateAvailability(cISC4City& city, const Condition& condition);

		std::vector<uint32_t> types_;
		std::size_t next_ = 0;
		std::vector<Building> buildings_;
		std::vector<Condition> conditions_;
		bool complete_ = false;
	};
}
