// Reads what the player can choose in the menus of the game, a part at a time: with many plugins there are tens of thousands
// of buildings.
#pragma once
#include "catalogue/CatalogueModel.h"

#include "cGZPersistResourceKey.h"

#include <cstdint>
#include <optional>
#include <set>
#include <utility>
#include <vector>

class cISC4City;

namespace Catalogue
{
	class Exemplar;

	class CatalogueReader
	{
	public:
		void Start(cISC4City& city);
		void Stop();
		bool IsComplete() const { return complete_; }

		// Reads for about this many milliseconds. True when something was added.
		bool Advance(cISC4City& city, uint32_t milliseconds);
		// Looks again which buildings with conditions are available. True when something changed.
		// `everythingUnlocked`: the cheat of the game is on.
		bool UpdateAvailability(cISC4City& city, bool everythingUnlocked);
		// True for an item of the window that can be used now.
		bool IsAvailable(Use use, uint32_t id) const;

		const Catalogue::Content& Content() const { return content_; }

	private:
		// A building that the game does not always allow.
		struct Condition
		{
			std::size_t item;         // index in content_.items
			uint32_t onlyOnce;        // 0: no limit
			bool needsToBeEarned;
			bool isNuclear;
			std::optional<uint32_t> ferry;   // the kind of a ferry terminal: 0 for passengers, 1 for cars too
		};

		void ReadMenuItem(const cGZPersistResourceKey& key);
		void ReadSubmenu(const Exemplar& exemplar, const cGZPersistResourceKey& key);
		void ReadNetworkOrPlant(const Exemplar& exemplar, const cGZPersistResourceKey& key);
		void ReadGodTool(const Exemplar& exemplar, const cGZPersistResourceKey& key);
		void ReadBuilding(cISC4City& city, uint32_t type);
		Conditions ConditionsNow(cISC4City& city, const Condition& condition, bool everythingUnlocked) const;
		// True when something changed.
		bool Update(cISC4City& city, const Condition& condition, bool everythingUnlocked);

		std::vector<cGZPersistResourceKey> menuItems_;   // submenus, networks and plants
		std::size_t nextMenuItem_ = 0;
		std::set<std::pair<uint32_t, uint32_t>> seen_;   // group and instance: plugins can have an item twice
		std::vector<uint32_t> buildings_;
		std::size_t nextBuilding_ = 0;
		Catalogue::Content content_;
		std::vector<Condition> conditions_;
		bool complete_ = false;
	};
}
