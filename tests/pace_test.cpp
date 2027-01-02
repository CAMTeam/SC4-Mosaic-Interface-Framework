// Tests of how often the game is read. Build: see .github/workflows/tests.yml.
#include "core/Pace.h"

#include <cstdio>

namespace
{
	int failures = 0;

	void Check(bool isRight, const char* what)
	{
		if (isRight) return;
		std::printf("FAILED: %s\n", what);
		++failures;
	}

	void TestCalm()
	{
		Pace pace(250);
		Check(pace.IsDue(1000), "the first reading is at once");
		pace.Done(1000);
		Check(!pace.IsDue(1249) && pace.IsDue(1250), "calm");
	}

	void TestLively()
	{
		Pace pace(250);
		pace.Done(1000);
		pace.Wake(1100);
		Check(!pace.IsDue(1100), "the game has not answered in the same frame");
		Check(pace.IsDue(1101), "but in the next one");
		pace.Done(1116);
		Check(!pace.IsDue(1148) && pace.IsDue(1149), "then often");
		pace.Done(1499);
		Check(pace.IsDue(1532), "until the end");
		pace.Done(1500);
		Check(!pace.IsDue(1749) && pace.IsDue(1750), "then calm again");
	}

	void TestPulling()
	{
		// At 100 frames per second for a second, with the mouse moving in every one.
		Pace pace(250);
		int readings = 0;
		for (uint64_t now = 1000; now < 2000; now += 10)
		{
			if (pace.IsDue(now)) { ++readings; pace.Done(now); }
			pace.Wake(now);
		}
		Check(readings >= 20 && readings <= 31, "not in every frame");
	}

	void TestSlowReading()
	{
		Pace pace(250);
		pace.Done(1000, 20);
		pace.Wake(1030);
		Check(!pace.IsDue(1099) && pace.IsDue(1100), "a slow reading comes less often");
		pace.Done(1100, 2);
		Check(pace.IsDue(1133), "until it is fast again");
	}

	void TestFastAnyway()
	{
		Pace pace(10);
		pace.Done(1000);
		pace.Wake(1000);
		pace.Done(1005);
		Check(pace.IsDue(1015), "never slower than when it is calm");
	}
}

int main()
{
	TestCalm();
	TestLively();
	TestPulling();
	TestSlowReading();
	TestFastAnyway();
	if (failures == 0) std::printf("All tests of the pace passed.\n");
	return failures == 0 ? 0 : 1;
}
