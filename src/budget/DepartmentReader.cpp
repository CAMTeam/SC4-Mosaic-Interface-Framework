// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * Budget simulator, vtable 0x00AB0908; departments 0x00AB0EB0; lines 0x00AB0F58. The slots and arguments of gzcom-dll were
//    compared with them.
//  * The groups are those of the buttons of the original window, 0x00768D0E to 0x00768E04. Their names come from the game.
//  * Which lines the original window shows, and how: 0x007898A0. The departments and lines of plugins, like those of
//    https://github.com/0xC0000054/sc4-custom-budget-departments, are ordinary ones of the budget simulator and need nothing more.
//  * The names of lines and buildings are strings of the game itself (cRZString), so SC4String and not cRZBaseString.
//  * Funding of one building: the budget item of its purpose has the cost and the funding (GetBudgetItemForPurpose, 0x00691880).
//    The original sets it through the simulator of the building (0x0077BC90). Those of police (0x006AD530), fire (the same function)
//    and power (0x006EB580) only call SetLocalFundingPercent; the one of schools and hospitals (0x006F8290) also notes that it
//    must calculate again, so it is called here too.
//  * The lists and vectors of the game have a reference for each entry. SC4Vector and SC4List release them: do not do it here.
// Confidence: probable. Not yet tested in game.

#include "budget/DepartmentReader.h"
#include "catalogue/CatalogueModel.h"

#include "cIGZString.h"
#include "cISC4BudgetSimulator.h"
#include "cISC4BuildingOccupant.h"
#include "cISC4City.h"
#include "cISC4DepartmentBudget.h"
#include "cISC4LineItem.h"
#include "cISC4Occupant.h"
#include "cISC4ResidentialSimulator.h"
#include "cISCPropertyHolder.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "SC4List.h"
#include "SC4Percentage.h"
#include "SC4String.h"
#include "SC4Vector.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <tuple>

namespace
{
	using namespace Budget;

	constexpr uint32_t kGroups[] = { 0xAA369059, 0x4A357B40, 0x6A357B7F, 0x4A357EAF, 0x6A357B96, 0xEA597195, 0x0A5A72D1 };

	// What a building gets money for: the "Budget Item: Purpose" of its exemplar. The ones that the original window can set.
	enum Purpose : uint32_t
	{
		kPolice = 0x0A567BAA,
		kFire = 0xEA567BC3,
		kPowerPlant = 0xCA58E540,
		kSchoolStaff = 0xEA5654B6,
		kSchoolBuses = 0x4A5654BA,
		kHospitalStaff = 0xCA565486,
		kAmbulances = 0xEA56549E
	};
	constexpr uint32_t kPurposes[] = { kPolice, kFire, kPowerPlant, kSchoolStaff, kSchoolBuses, kHospitalStaff, kAmbulances };

	static_assert(offsetof(cISC4BudgetSimulator::BudgetItem, cost) == 0x10 && sizeof(cISC4BudgetSimulator::BudgetItem) == 0x20);

	using BuildingList = SC4List<cISCPropertyHolder*>;

	std::string TextOf(const cIGZString& text) { return Catalogue::ToUtf8({ text.ToChar(), text.Strlen() }); }

	uint64_t IdOf(const cISCPropertyHolder* building) { return reinterpret_cast<uintptr_t>(building); }

	// False when the department has no lines at all, not even hidden ones.
	bool ReadLines(cISC4DepartmentBudget& budget, std::vector<Line>& lines)
	{
		bool hasLines = false;
		SC4Vector<cISC4LineItem*> items;
		budget.GetAllLineItems(items);
		for (cISC4LineItem* const item : items)
		{
			if (!item) continue;
			hasLines = true;
			const bool isIncome = item->GetType() == cISC4LineItem::Type::Income;
			const uint32_t flags = static_cast<uint32_t>(item->GetDisplayFlags());
			const bool isVisible = (flags & static_cast<uint32_t>(cISC4LineItem::DisplayFlag::ShowLineItem)) != 0;
			// The original looks at the full cost: a building without funding is still there.
			if (!IsLineShown(item->GetID(), isVisible, isIncome ? item->GetIncome() : item->GetFullExpenses())) continue;
			Line line;
			line.id = item->GetID();
			SC4String name;
			item->GetName(reinterpret_cast<intptr_t&>(name));
			line.name = TextOf(name);
			line.income = isIncome ? item->GetIncome() : -item->GetCurrentExpenses();
			if (flags & static_cast<uint32_t>(cISC4LineItem::DisplayFlag::ShowSecondaryInfoField)) line.count = item->GetSecondaryInfoField();
			lines.push_back(std::move(line));
		}
		return hasLines;
	}

	// Pupils of a school or patients of a hospital, and how many it can have with its funding. As 0x00785740.
	std::string UsageOf(cISC4ResidentialSimulator& simulator, cISC4Occupant& building, bool isSchool)
	{
		// The game writes only numbers, up to 0x3B (0x006F91C0 and 0x006F7E80).
		struct QueryData { uint32_t before[9]; int32_t people; uint32_t after[6]; } query = {};
		static_assert(offsetof(QueryData, people) == 0x24 && sizeof(QueryData) == 0x40);
		const intptr_t data = reinterpret_cast<intptr_t>(&query);
		if (!(isSchool ? simulator.GetSchoolQueryData(&building, data) : simulator.GetHospitalQueryData(&building, data))) return {};
		uint32_t capacity = 0, staff = 0;
		simulator.EstimateCurrentOccupantCapacity(&building, capacity, staff);
		return std::to_string(query.people) + " / " + std::to_string(capacity);
	}

	Building ReadBuilding(cISC4City& city, cISC4BudgetSimulator& simulator, cISCPropertyHolder& source, uint32_t purpose)
	{
		Building building;
		building.id = IdOf(&source);
		building.purpose = purpose;
		cISC4BudgetSimulator::BudgetItem item{};
		if (simulator.GetBudgetItemForPurpose(&source, purpose, item))
		{
			building.funding = item.localFundingPercentage;
			building.expenses = std::llround(static_cast<double>(item.cost) * item.localFundingPercentage);
		}
		cRZAutoRefCount<cISC4BuildingOccupant> named;
		if (source.QueryInterface(GZIID_cISC4BuildingOccupant, named.AsPPVoid()))
		{
			SC4String name;
			named->GetName(name);
			building.name = TextOf(name);
		}
		cISC4ResidentialSimulator* const residents = city.GetResidentialSimulator();
		cRZAutoRefCount<cISC4Occupant> occupant;
		if (residents && (purpose == kSchoolStaff || purpose == kHospitalStaff) && source.QueryInterface(GZIID_cISC4Occupant, occupant.AsPPVoid()))
			building.usage = UsageOf(*residents, *occupant, purpose == kSchoolStaff);
		return building;
	}

	void ReadBuildings(cISC4City& city, cISC4BudgetSimulator& simulator, cISC4DepartmentBudget& budget, std::vector<Building>& buildings)
	{
		for (const uint32_t purpose : kPurposes)
		{
			BuildingList list;
			budget.GetLocallyFundedItemsByPurpose(purpose, list);
			for (cISCPropertyHolder* const building : list) if (building) buildings.push_back(ReadBuilding(city, simulator, *building, purpose));
		}
		std::sort(buildings.begin(), buildings.end(), [](const Building& a, const Building& b) {
			return std::tie(a.name, a.id, a.purpose) < std::tie(b.name, b.id, b.purpose); });
	}

	Department ReadDepartment(cISC4DepartmentBudget& budget, uint32_t group)
	{
		Department department;
		department.id = budget.GetDepartmentID();
		department.group = group;
		cRZBaseString name;
		// Its result means nothing: the function ends in an assignment of the string (0x0060FB60).
		budget.GetDepartmentName(name);
		department.name = TextOf(name);
		department.expenses = budget.GetTotalExpenses();
		department.income = budget.GetTotalIncome();
		const SC4Percentage* const funding = budget.GetFundingPercentage();
		const SC4Percentage* const highest = budget.GetMaxAllowedFundingPercentage();
		if (funding) department.funding = funding->percentage;
		if (highest) department.highestFunding = highest->percentage;
		department.canChange = funding && highest && highest->percentage > 0.0f && !budget.GetIsFixedFunding() && budget.GetIdealMonthlyFunding() != 0;
		department.hasBuildings = std::any_of(std::begin(kPurposes), std::end(kPurposes), [&](uint32_t purpose) { return budget.HasLocallyFundedItemsByPurpose(purpose); });
		department.isPermanent = IsPermanent(group, ReadLines(budget, department.lines));
		return department;
	}

	void ReadGroups(cISC4BudgetSimulator& simulator, std::vector<Group>& groups)
	{
		groups.clear();
		SC4Vector<cISC4BudgetSimulator::BudgetGroupInfo> known;
		simulator.GetAllGroups(known);
		for (const uint32_t id : kGroups)
			for (const cISC4BudgetSimulator::BudgetGroupInfo& group : known)
				if (group.groupID == id) { groups.push_back({ id, TextOf(group.groupName) }); break; }
	}

	void ApplyToResidents(cISC4City& city, cISC4BudgetSimulator& simulator, cISCPropertyHolder& building, uint32_t purpose, float funding)
	{
		cISC4ResidentialSimulator* const residents = city.GetResidentialSimulator();
		cRZAutoRefCount<cISC4Occupant> occupant;
		if (!residents || !building.QueryInterface(GZIID_cISC4Occupant, occupant.AsPPVoid())) return;
		const bool isSchool = purpose == kSchoolStaff || purpose == kSchoolBuses;
		// The game sets both at once: the other one keeps its value.
		const auto fundingOf = [&](uint32_t wanted) {
			cISC4BudgetSimulator::BudgetItem item{};
			if (wanted == purpose) return SC4Percentage{ funding };
			return SC4Percentage{ simulator.GetBudgetItemForPurpose(&building, wanted, item) ? item.localFundingPercentage : 1.0f };
		};
		const SC4Percentage staff = fundingOf(isSchool ? kSchoolStaff : kHospitalStaff);
		const SC4Percentage vehicles = fundingOf(isSchool ? kSchoolBuses : kAmbulances);
		residents->SetOccupantFundingPercentages(occupant, staff, vehicles, isSchool);
	}
}

void Budget::ReadDepartments(cISC4City& city, cISC4BudgetSimulator& simulator, uint32_t departmentWithBuildings, Data& data)
{
	ReadGroups(simulator, data.groups);
	data.departments.clear();
	for (const Group& group : data.groups)
	{
		SC4Vector<cISC4DepartmentBudget*> budgets;
		simulator.GetDepartmentBudgetsInGroup(group.id, budgets);
		for (cISC4DepartmentBudget* const budget : budgets)
		{
			if (!budget) continue;
			Department department = ReadDepartment(*budget, group.id);
			if (department.id == departmentWithBuildings) ReadBuildings(city, simulator, *budget, department.buildings);
			data.departments.push_back(std::move(department));
		}
	}
}

void Budget::ApplyBuildingFunding(cISC4City& city, const Change& change)
{
	cISC4BudgetSimulator* const simulator = city.GetBudgetSimulator();
	cISC4DepartmentBudget* const budget = simulator ? simulator->GetDepartmentBudget(change.id) : nullptr;
	if (!budget || std::find(std::begin(kPurposes), std::end(kPurposes), change.purpose) == std::end(kPurposes)) return;
	// Only a building that is in the list now: the one of the window can be gone.
	BuildingList list;
	budget->GetLocallyFundedItemsByPurpose(change.purpose, list);
	for (cISCPropertyHolder* const building : list)
	{
		if (!building || IdOf(building) != change.building) continue;
		const SC4Percentage* const highest = budget->GetMaxAllowedFundingPercentage();
		SC4Percentage funding{ FundingToSet(change.value, highest ? highest->percentage : 1.0f) };
		if (change.purpose == kPolice || change.purpose == kFire || change.purpose == kPowerPlant) budget->SetLocalFundingPercent(building, &funding, change.purpose);
		else ApplyToResidents(city, *simulator, *building, change.purpose, funding.percentage);
		return;
	}
}
