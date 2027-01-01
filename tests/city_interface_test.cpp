// Tests of src/city/StatusModel.cpp, src/city/Tools.cpp and the icons. Build: see the "windows" job of
// .github/workflows/tests.yml.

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

	void TestToolbar(bool founded)
	{
		const IconSet icons;
		for (const Tool& tool : Toolbar(founded))
		{
			Check(icons.Has(tool.icon), tool.icon.data());
			Check(tool.items.empty() != (tool.action.kind == ActionKind::None), "a tool has either items or an action");
			std::set<uint32_t> ids;
			for (const Item& item : tool.items)
			{
				Check(item.action.kind != ActionKind::None, "every item does something");
				Check(ids.insert(item.action.id).second, "no action twice in one tool");
			}
		}
	}

	void TestNewCity()
	{
		for (const Tool& tool : Toolbar(false))
			for (const Item& item : tool.items) Check(item.label != Text::ObliterateCity, "a city that is not founded cannot be obliterated");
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
	TestNewCity();
	TestWayBack();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
