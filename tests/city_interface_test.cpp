// Tests of src/city/StatusModel.cpp, src/city/Tools.cpp and the icons. Build: see the "windows" job of
// .github/workflows/tests.yml.

#include "catalogue/CatalogueModel.h"
#include "city/StatusModel.h"
#include "city/Tools.h"
#include "core/Movable.h"
#include "dialogs/DialogPanel.h"
#include "icons/IconSet.h"
#include "region/RegionPanel.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <utility>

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
		0x0AA44505, 0x0992FD36, 0x4BFC8C2F, 0x6BFC8C55 };

	// The commands that the view of the city listens to: the list at 0x00ABC070 of SimCity 4.exe 1.1.641. Others do nothing.
	const std::set<uint32_t> kViewCommands = {
		0xA6B79602, 0xA6B79612, 0xA6B79621, 0x06CDB65B, 0xAA7FB7E0, 0x4A7FB7E2, 0x4A7FB7E9, 0xABBBCA64, 0x26D31EC0, 0x26D31EC1, 0x26D31EC4,
		0x26D31EC5, 0x0AB99380, 0x26C63341, 0x26C63343, 0x26C63344, 0x0772FAD4, 0x08DAC3E8, 0x08DAC3E7, 0x66956816, 0x66956814, 0x44778231,
		0x44778233, 0x26D31EC2, 0xAA5CF1E3, 0xCA1B1E64, 0xAA1B2002, 0x4A44667F, 0xAC083D7D, 0x6A935C34, 0x6A935CA4, 0x6A935CA8, 0x6A935CAB,
		0x6A935CAD, 0x6A935CB0, 0x6A935CB2, 0x6A935CB5, 0x6A935CB7, 0x6A935CBA, 0x6A935CBD, 0x6A935CBF, 0x6A935CC2, 0x6A935CC4, 0x6A935CC7,
		0x2BCBD5F1, 0x6A935CC9, 0x6A935CCC, 0x6A935CD5, 0x6A935CD1, 0x6A935CD8, 0x2A9484DA, 0x2A948275, 0x6A935CDD, 0x2A9484F2, 0x2A948272,
		0x6A935CE0, 0x2A9484FF, 0x2A94826E, 0x6A935CE2, 0x2A94850B, 0x2A94826B, 0x6A935CE5, 0x6A935CE8, 0x6A935CF1, 0x6A935CF3, 0x6A935CF4,
		0x6A935CF7, 0x6A935D0B, 0x6A935D0E, 0x6A935D11, 0x6A935D17, 0x6A935D1A, 0x6A935D1D, 0x6A935D25, 0x6A935D2B, 0x6A935D28, 0x6A935D2E,
		0x6A935D36, 0x6A935D39, 0xCA935DBD, 0x6A935DC0, 0x6A935DC2, 0x6A935DC5, 0x6B730F78, 0x6A935DC9, 0x6A935DDA, 0x2B79E72B, 0x6A935DDD,
		0x6A935DDF, 0x2BFE11C9, 0x6A935DE3, 0x6A935DE6, 0x6A935DEB, 0x6A935DEE, 0x6A935DF1, 0x6A935DF4, 0x2BFE0BEA, 0x6A935DF7, 0x6A935DFA,
		0x6A935DFD, 0x6A935E0A, 0x6A935E0D, 0x6A935E14, 0x6A935E11, 0x6A935E17, 0x2BFE1095, 0xEC3E82F8, 0x6A935E1E, 0x6A935E21, 0x6A935E27,
		0x6A935E2A, 0x6A935E2D, 0x6A935E34, 0x6A935E45, 0x6A935E4B, 0x6A935E36, 0x6A935E37, 0x6A935E39, 0x6A935E3C, 0x6A935E3F, 0x2A94A04B,
		0x2A94A5B6, 0x6AA9FE51, 0x0B980581, 0x0B980587, 0x6B98058A, 0x6A9391A0, 0x6A9753EA, 0x6A9753ED, 0x6A9757C2, 0xCAB22C64, 0xABCDEE11 };

	bool IsKnown(const Action& action)
	{
		const bool clicks = action.kind == ActionKind::Button || action.kind == ActionKind::Panel;
		if (action.kind == ActionKind::Command) return kViewCommands.contains(action.id);
		if (action.kind == ActionKind::Direct) return kMenuButtons.contains(action.id);
		return !clicks || kOriginalButtons.contains(action.id);
	}

	// The buttons of the region view that its click handler knows (0x007AFAA0), from the UI script 0xAA920991.
	const std::set<uint32_t> kRegionButtons = { 0x2A5B0000, 0x2A5B0001, 0x2A5B0002, 0xCA5CFEE2, 0xEA5A96E6, 0xABA290E1, 0xCBA290EC, 0x8A1DA655, 0xCA1DA670,
		0x098F4F6C, 0xA98F4F88, 0x0A5510A9, 0x26C10A3E };

	void TestRegion()
	{
		const IconSet icons;
		std::set<uint32_t> buttons;
		bool hasSettings = false, hasOriginal = false;
		const auto add = [&](const Action& action) {
			hasSettings = hasSettings || action.kind == ActionKind::Settings;
			hasOriginal = hasOriginal || action.kind == ActionKind::Original;
			if (action.kind == ActionKind::Region || action.kind == ActionKind::RegionSwitch) Check(buttons.insert(action.id).second, "a button of the region only once"); };
		for (const Tool& tool : RegionToolbar())
		{
			Check(icons.Has(tool.icon), tool.icon.data());
			add(tool.action);
			for (const Item& item : tool.items) { Check(icons.Has(item.icon), item.icon.data()); add(item.action); }
		}
		Check(buttons == kRegionButtons, "every function of the original region view");
		Check(hasSettings && hasOriginal, "the settings and the way back");

		// Those of the window of a city, from the UI scripts 0xCA539340 and 0x0A8CD184.
		using namespace Region::CityButton;
		Check(kPlay == 0x4A560000 && kClose == 0x4A560001 && kImport == 0x4A560002 && kDelete == 0x4A560003, "the buttons of a city");
		const Box original{ 800, 400, 258, 239 };
		const Box place = Region::PlaceCity(original, 450, 470, 1920, 0, 1080);
		Check(place.Bottom() <= original.Bottom() + 1 && place.top <= original.top && place.left <= original.left && place.Right() >= original.Right(), "it grows upwards and covers the original");
		Check(Region::PlaceCity({ 800, 60, 258, 239 }, 450, 470, 1920, 40, 1080).top == 40, "no room above: down");
		Check(Region::PlaceCity({ 800, 20, 258, 239 }, 450, 470, 1920, 40, 1080).top == 20, "the original under a bar");
		Check(Region::PlaceCity({ 800, -100, 258, 239 }, 450, 470, 1920, 40, 1080).top == 0, "the original partly above the screen");
		Check(Region::PlaceCity({ 800, 850, 258, 239 }, 450, 470, 1920, 102, 1032).Bottom() == 1032, "over the taskbar");

		RegionalCityData data;
		Check(!BuildCity(data, kEnglish).founded && BuildCity(data, kEnglish).name.empty(), "no city yet");
		data.founded = true; data.name = "Sarasota"; data.funds = -2500; data.residents = 1234567; data.mayorRating = 46; data.difficulty = 7;
		const RegionalCity city = BuildCity(data, kEnglish);
		Check(city.name == "Sarasota" && city.funds == "-\xC2\xA7" "2,500" && city.fundsAreNegative && city.residents == "1,234,567" && city.rating == "73 %" && city.difficulty == 2, "a city");
		Check(BuildStatus(RegionData{ "Jonica", 21, 7697726, 0, 15 }, kEnglish).population == "7,697,726", "the region");
	}

	void TestToolbar(bool founded)
	{
		const IconSet icons;
		for (const Tool& tool : Toolbar(founded))
		{
			Check(icons.Has(tool.icon), tool.icon.data());
			Check(tool.items.empty() != (tool.action.kind == ActionKind::None), "a tool has either items or an action");
			Check(IsKnown(tool.action), "the button is on an original toolbar");
			std::set<std::pair<ActionKind, uint32_t>> actions;
			for (const Item& item : tool.items)
			{
				Check(item.action.kind != ActionKind::None, "every item does something");
				Check(IsKnown(item.action), "the button of an item is on an original toolbar");
				Check(item.icon.empty() != (item.colour == 0), "an item has an icon or a colour");
				Check(item.icon.empty() || icons.Has(item.icon), item.icon.data());
				Check(actions.insert({ item.action.kind, item.action.id }).second, "no action twice in one tool");
			}
		}
	}

	void TestIconsOfThemes()
	{
		IconSet icons;
		const std::string square = R"(<svg viewBox="0 0 24 24"><path fill="#E8EAF0" d="M4 4h16v16H4z"/></svg>)";
		Check(icons.Replace("fire", square).empty() && icons.Has("fire"), "a simple icon");
		Check(!icons.Replace("flame", square).empty() && !icons.Has("flame"), "an unknown name");
		Check(!icons.Replace("fire", "").empty() && !icons.Replace("fire", "no icon").empty() && !icons.Replace("fire", "<svg viewBox=\"0 0 24 24\"></svg>").empty(), "nothing to draw");
		Check(!icons.Replace("fire", R"svg(<svg viewBox="0 0 24 24"><linearGradient id="a"><stop offset="0" stop-color="#F00"/><stop offset="1" stop-color="#00F"/></linearGradient><path fill="url(#a)" d="M4 4h16v16z"/></svg>)svg").empty(), "a gradient");
		Check(!icons.Replace("fire", "<svg viewBox=\"0 0 24 24\"><path d=\"M4 4h16v16z\"/>" + std::string(60000, ' ') + "</svg>").empty(), "a file that is too long");
		const auto with = [](const std::string& inside) { return "<svg viewBox=\"0 0 24 24\">" + inside + "</svg>"; };
		Check(!icons.Replace("fire", with(R"x(<style>.a{class:a}</style><path class="a" d="M4 4h16v16z"/>)x")).empty(), "a style sheet, in which NanoSVG can lose its way");
		Check(!icons.Replace("fire", with(R"x(<
style >.a{fill:red}</style><path d="M4 4h16v16z"/>)x")).empty(), "written in another way");
		Check(icons.Replace("fire", with(R"x(<!-- <style>.a{class:a}</style> --><path class="a" style="fill:#F00" d="M4 4h16v16z"/>)x")).empty(), "only in a note");
		Check(!icons.Replace("fire", with(R"x(<path d="M4 4h90000v16z"/>)x")).empty(), "a shape far outside");
		Check(!icons.Replace("fire", with(R"x(<path stroke="#F00" stroke-width="5000" d="M4 4h16v16z"/>)x")).empty(), "a line that covers the window");
		Check(!icons.Replace("fire", with(R"x(<path display="none" d="M4 4h16v16z"/>)x")).empty(), "only a hidden shape");
		std::string path = "<svg viewBox=\"0 0 24 24\"><path d=\"M1 1";
		for (int n = 0; n < 101; ++n) path += n % 2 ? "l9 1" : "l-9 0";
		Check(!icons.Replace("fire", path + "z\"/></svg>").empty(), "too many points");
		Check(icons.Replace("fire", with("<!-- a note without an end <path d=\"M4 4h16v16z\"/>")) != "", "a note without an end");
		Check(IconSet::InstanceOf("fire") == 0x8EAB16D9, "the number in a .dat, as in tools/build_theme.py");
		Check(icons.Names().size() == IconSet().Names().size(), "the names stay");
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
			bool found = false, hasSettings = false;
			for (const Tool& tool : Toolbar(founded))
				for (const Item& item : tool.items)
				{
					found = found || item.action.kind == ActionKind::Original;
					hasSettings = hasSettings || item.action.kind == ActionKind::Settings;
				}
			Check(found, "the original interface can always be brought back");
			Check(hasSettings, "a theme can be chosen as god and as mayor");
		}
	}

	// Moves the mouse in small steps with the button held, and calls `draw` in every frame.
	template<class Draw> void Hold(ImVec2 from, ImVec2 to, Draw draw)
	{
		ImGuiIO& io = ImGui::GetIO();
		const auto frame = [&](ImVec2 mouse, bool isDown) {
			io.AddMousePosEvent(mouse.x, mouse.y);
			io.AddMouseButtonEvent(0, isDown);
			ImGui::NewFrame();
			draw();
			ImGui::EndFrame(); };
		constexpr int kSteps = 10;
		for (int n = 0; n < 3; ++n) frame(from, false);
		for (int n = 0; n <= kSteps; ++n) frame(ImVec2(from.x + (to.x - from.x) * static_cast<float>(n) / kSteps, from.y + (to.y - from.y) * static_cast<float>(n) / kSteps), true);
		for (int n = 0; n < 2; ++n) frame(to, false);
	}

	void TestMoving()
	{
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO();
		io.IniFilename = nullptr;
		io.DisplaySize = ImVec2(1000.0f, 800.0f);
		io.DeltaTime = 1.0f / 60.0f;
		io.ConfigInputTrickleEventQueue = false;
		unsigned char* pixels = nullptr;
		int width = 0, height = 0;
		io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

		Movable movable;
		ImVec2 at;
		const auto window = [&] {
			const ImVec2 size(200.0f, 100.0f);
			at = movable.Place(ImVec2(100.0f, 100.0f), size);
			ImGui::SetNextWindowPos(at);
			ImGui::SetNextWindowSize(size);
			ImGui::Begin("window", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
			ImGui::SetCursorScreenPos(ImVec2(at.x + 170.0f, at.y));
			ImGui::InvisibleButton("close", ImVec2(30.0f, 30.0f));
			movable.Follow(30.0f);
			ImGui::End(); };
		Hold(ImVec2(110, 110), ImVec2(160, 150), window);
		Check(at.x == 150.0f && at.y == 140.0f, "a window goes with the mouse");
		Hold(ImVec2(160, 200), ImVec2(260, 210), window);
		Check(at.x == 150.0f && at.y == 140.0f, "only by its title");
		Hold(ImVec2(330, 150), ImVec2(400, 210), window);
		Check(at.x == 150.0f && at.y == 140.0f, "not by a button");
		Hold(ImVec2(160, 150), ImVec2(-500, 2000), window);
		Check(at.x == 0.0f && at.y == 700.0f, "it stays on the screen");

		// One of the game: every step is passed on to the original.
		Dialogs::Dialog dialog;
		dialog.id = 1;
		dialog.place = { 400, 300, 600, 400 };
		dialog.controls.resize(1);
		dialog.controls[0].kind = Dialogs::Kind::Button;
		dialog.controls[0].id = 2;
		dialog.controls[0].text = "Close";
		dialog.controls[0].area = { 100, 60, 190, 90 };
		Dialogs::Panel panel;
		const IconSet icons;
		int clicks = 0;
		const auto mirror = [&] {
			const Dialogs::Action action = panel.Draw(dialog, [](uint64_t) { return Dialogs::Picture(); }, icons, 1.0f, 0.0f, 800.0f);
			if (action.kind == Dialogs::Action::Kind::Click) ++clicks;
			if (action.kind != Dialogs::Action::Kind::Move) return;
			dialog.place.left += action.x; dialog.place.right += action.x;
			dialog.place.top += action.y; dialog.place.bottom += action.y; };
		Hold(ImVec2(420, 320), ImVec2(470, 340), mirror);
		Check(dialog.place.left == 450 && dialog.place.top == 320 && clicks == 0, "the original goes with the mouse");
		Hold(ImVec2(600, 395), ImVec2(600, 395), mirror);
		Check(dialog.place.left == 450 && clicks == 1, "a button is still a button");
		// Twice as large, at the edge: it is not over the middle of the original.
		dialog.id = 3;
		dialog.place = { 0, 300, 200, 400 };
		ImVec2 corner;
		const auto large = [&] {
			const Dialogs::Action action = panel.Draw(dialog, [](uint64_t) { return Dialogs::Picture(); }, icons, 2.0f, 0.0f, 800.0f);
			corner = ImVec2(std::max(static_cast<float>(dialog.place.left) - 100.0f, 0.0f), 0.0f);
			if (action.kind != Dialogs::Action::Kind::Move) return;
			dialog.place.left += action.x; dialog.place.right += action.x;
			dialog.place.top += action.y; dialog.place.bottom += action.y; };
		Hold(ImVec2(20, 280), ImVec2(80, 280), large);
		Check(std::abs(corner.x - 60.0f) <= 1.0f, "it follows the mouse at once");
		const int32_t place = dialog.place.left;
		dialog.isMovable = false;
		Hold(ImVec2(100, 280), ImVec2(200, 280), large);
		Check(dialog.place.left == place, "the headlines stay");
		ImGui::DestroyContext();
	}
}

int main()
{
	TestDemandBar();
	TestStatus();
	TestToolbar(false);
	TestToolbar(true);
	TestRegion();
	TestIconsOfThemes();
	TestCatalogue();
	TestNewCity();
	TestWayBack();
	TestMoving();
	std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
	return failures ? 1 : 0;
}
