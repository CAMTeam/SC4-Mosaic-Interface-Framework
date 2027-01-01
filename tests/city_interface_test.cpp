// Tests of src/city/StatusModel.cpp, src/city/Tools.cpp and the icons. Build: see the "windows" job of
// .github/workflows/tests.yml.

#include "catalogue/CatalogueModel.h"
#include "city/StatusModel.h"
#include "city/Tools.h"
#include "icons/IconSet.h"

#include <cmath>
#include <cstdio>
#include <set>

using namespace City;

namespace
{
	constexpr Population::NumberStyle kEnglish{ ',', '.' };
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		if (ok) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	void TestDemandBar()
	{
		Check(DemandBar({ 0.0f, 6000.0f, -6000.0f }) == 0.0f, "no demand");
		Check(DemandBar({ 6000.0f, 6000.0f, -6000.0f }) == 1.0f, "full");
		Check(DemandBar({ -6000.0f, 6000.0f, -6000.0f }) == -1.0f, "full below zero");
		Check(DemandBar({ 9000.0f, 6000.0f, -6000.0f }) == 1.0f, "never over the end");
		// (ln 100 / ln 10000 + 100 / 10000) / 2 = (0.5 + 0.01) / 2
		Check(std::fabs(DemandBar({ 100.0f, 10000.0f, -1.0f }) - 0.255f) < 1e-5f, "the curve of the game");
		Check(DemandBar({ 100.0f, 0.0f, 0.0f }) == 0.0f, "no scale yet");
		Check(DemandBar({ std::nanf(""), 6000.0f, -6000.0f }) == 0.0f, "a broken number");
	}

	void TestStatus()
	{
		StatusData data;
		data.funds = -1500;
		data.monthlyBalance = 2417;
		data.mayorRating = 46;
		data.demands[0].value = 3200.4f;
		data.demands[1].value = -900.0f;
		const Status status = BuildStatus(data, kEnglish);
		Check(status.funds == "-\xC2\xA7" "1,500" && status.fundsAreNegative, "debt");
		Check(status.balance == "+\xC2\xA7" "2,417" && !status.balanceIsNegative, "balance");
		Check(status.rating == "73 %", "rating");
		Check(status.demands[0] == "+3,200" && status.demands[1] == "-900" && status.demands[2] == "0", "demand in numbers");
		data.mayorRating = -100;
		Check(BuildStatus(data, kEnglish).rating == "0 %", "worst rating");
		data.monthlyBalance = 0;
		Check(BuildStatus(data, kEnglish).balance == "\xC2\xA7" "0", "no balance has no sign");
	}

	// The buttons of the original toolbars, which the game's click handler expects: UI scripts 0x2BC90671 (mayor toolbar and
	// dashboard), 0xAA53E3EA and 0x69E3D347 (god toolbars) of SimCity_1.dat.
	const std::set<uint32_t> kOriginalButtons = {
		0x8991EE08, 0x0991EE13, 0xA994824D, 0xE991EE2F, 0x0991EE39, 0xE999C820, 0x6991EE42,
		0xAA9211B3, 0xABC54125, 0x49EDF9B7, 0x00000041, 0x99887755, 0x15200002, 0x15200003,
		0xAA5543A1, 0x4A551A6B, 0x69B9324A, 0xA9ED5617, 0x49E95D2B, 0x8A32DDDB };

	// The buttons of the original menus 0x09923283, 0xE9923283, 0xAAA44448 and 0x899302FC that work without their menu.
	const std::set<uint32_t> kMenuButtons = { 0xEA32DDBB, 0x4A32DDC7, 0xEA32DDE5, 0x899231E6, 0x0AA44502, 0x0AA44503, 0x0AA44504,
		0x0AA44505, 0x0992FD36 };

	bool IsKnown(const Action& action)
	{
		const bool clicks = action.kind == ActionKind::Button || action.kind == ActionKind::Panel;
		if (action.kind == ActionKind::Direct) return kMenuButtons.contains(action.id);
		return !clicks || kOriginalButtons.contains(action.id);
	}

	void TestToolbar(bool founded)
	{
		const IconSet icons;
		for (const Tool& tool : Toolbar(founded))
		{
			Check(icons.Has(tool.icon), tool.icon.data());
			Check(tool.items.empty() != (tool.action.kind == ActionKind::None), "a tool has either items or an action");
			Check(IsKnown(tool.action), "the button is on an original toolbar");
			std::set<uint32_t> ids;
			for (const Item& item : tool.items)
			{
				Check(item.action.kind != ActionKind::None, "every item does something");
				Check(IsKnown(item.action), "the button of an item is on an original toolbar");
				Check(item.icon.empty() != (item.colour == 0), "an item has an icon or a colour");
				Check(item.icon.empty() || icons.Has(item.icon), item.icon.data());
				Check(ids.insert(item.action.id).second, "no action twice in one tool");
			}
		}
	}

	void TestCatalogue()
	{
		const IconSet icons;
		for (const Catalogue::CategoryInfo& category : Catalogue::Categories()) Check(icons.Has(category.icon), category.icon.data());
		std::set<uint32_t> reachable;
		const auto add = [&](const Action& action) { if (action.kind == ActionKind::Catalogue) reachable.insert(action.id); };
		for (const Tool& tool : Toolbar(true))
		{
			add(tool.action);
			for (const Item& item : tool.items) add(item.action);
		}
		const auto has = [&](Catalogue::Category category) { return reachable.contains(static_cast<uint32_t>(category)); };
		using enum Catalogue::Category;
		Check(has(All) && has(Roads) && has(Rail) && has(Power) && has(Police) && has(Fire) && has(Education) && has(Health) && has(Parks) &&
			has(Plants) && has(Disasters), "the tools open their categories");
		Check(*reachable.rbegin() < Catalogue::Categories().size(), "and no other");
	}

	void TestNewCity()
	{
		for (const Tool& tool : Toolbar(false))
			for (const Item& item : tool.items) Check(item.label != Text::ObliterateCity, "a city that is not founded cannot be obliterated");
		std::set<uint32_t> reachable;
		for (const Tool& tool : Toolbar(false))
			for (const Item& item : tool.items) if (item.action.kind == ActionKind::Catalogue) reachable.insert(item.action.id);
		for (const Catalogue::CategoryInfo& info : Catalogue::Categories())
			Check((info.shelf != Catalogue::Shelf::City) == reachable.contains(static_cast<uint32_t>(info.category)), "a new city has all god tools and no buildings");
	}

	void TestWayBack()
	{
		for (const bool founded : { false, true })
		{
			bool found = false;
			for (const Tool& tool : Toolbar(founded))
				for (const Item& item : tool.items) found = found || item.action.kind == ActionKind::Original;
			Check(found, "the original interface can always be brought back");
		}
	}
}

int main()
{
	TestDemandBar();
	TestStatus();
	TestToolbar(false);
	TestToolbar(true);
	TestCatalogue();
	TestNewCity();
	TestWayBack();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
