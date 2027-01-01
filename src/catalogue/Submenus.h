// The menus inside the menus, in the format of the Submenus DLL: https://github.com/memo33/submenus-dll (README and source,
// commit 1e55d9b). MOSAIC reads the same plugins; none of that DLL's code is here. No game here, so the tests can run it.
#pragma once
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace Catalogue
{
	// The IDs of the buttons that open the original menus.
	namespace MenuId
	{
		constexpr uint32_t kFlora = 0x4A22EA06, kResidential = 0x29920899, kCommercial = 0xA998AF42, kIndustrial = 0xC998AF00;
		constexpr uint32_t kRoad = 0x6999BF56, kHighway = 0x31, kRail = 0x29, kMiscTransit = 0x299237BF;
		constexpr uint32_t kAirport = 0xE99234B3, kWaterTransit = 0xA99234A6;
		constexpr uint32_t kPower = 0x35, kWater = 0x39, kGarbage = 0x40, kPolice = 0x37, kFire = 0x38, kEducation = 0x42;
		constexpr uint32_t kHealth = 0x89DD5405, kLandmark = 0x09930709, kReward = 0x34, kPark = 0x3;
		// Of the god tools: the property that marks the items of the menu (0x007ED720), and the kind of a disaster (0x007F4CF2).
		constexpr uint32_t kMountains = 0x6A33D682, kValleys = 0xEA33D694, kLevel = 0x8A3143B7, kAnimals = 0x8A3F131B, kDisasters = 0x4A2B2464;
	}
	bool IsOriginalMenu(uint32_t id);

	struct Submenu
	{
		uint32_t id = 0;
		uint32_t parent = 0;    // an original menu or another submenu
		uint32_t icon = 0;
		int32_t order = 0;      // the game compares it with its sign (0x0040F091)
		std::string name;
		std::string description;
	};

	class SubmenuTree
	{
	public:
		std::size_t Size() const { return submenus_.size(); }
		void Add(Submenu submenu);
		// The original menu over this one, or the menu itself. 0 when it leads to none: then nobody can reach it.
		uint32_t RootOf(uint32_t id) const;
		bool IsReachable(uint32_t id) const { return RootOf(id) != 0; }
		const Submenu* Find(uint32_t id) const;
		// Those directly in one of these menus, in their order.
		std::vector<const Submenu*> In(std::span<const uint32_t> menus) const;
		// True when `menu` is `ancestor` or is somewhere inside it.
		bool IsInside(uint32_t menu, uint32_t ancestor) const;

	private:
		std::map<uint32_t, Submenu> submenus_;
	};

	// What decides the menus of a building. 0 or false: its exemplar does not say.
	struct Traits
	{
		std::vector<uint32_t> groups;         // 0xAA1DD396, occupant groups
		std::vector<uint32_t> submenus;       // 0xAA1DD399, the menus it asks for
		std::vector<uint32_t> departments;    // 0xEA54D283, of the budget
		std::vector<uint32_t> powerPlantTypes;   // 0x27812853
		uint32_t patients = 0;                // 0x69220415
		std::vector<uint32_t> queries;        // 0x2A499F85
		float height = 0.0f;                  // 0x27812810, metres
		bool hasJobs = false;                 // 0x27812834
		bool isConditional = false;           // 0xEA3209F8
	};

	// For a network or a plant: `menus` has the submenu it asks for, if any, and then its original menus. Keeps the submenu when
	// it exists, otherwise the original menus. The Submenus DLL hides a network whose submenu is missing; here it stays usable.
	void KeepMenusThatExist(std::vector<uint32_t>& menus, const SubmenuTree& tree);

	// The menus a building is in: those it asks for when they exist, otherwise those that fit its traits.
	std::vector<uint32_t> MenusOf(const Traits& traits, const SubmenuTree& tree);
}
