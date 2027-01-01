// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * A data view is an exemplar of the group 0x690F693F with the instance 0x4A0B6800 + mode (0x007A49D6). Its legend has
//    nine colours and texts, and a title (0x007A04F0), all from the LTEXT group 0x6A231EAA.
//  * Data views of plugins: the property Data View Button Cell of sc4-data-view-extensions
//    (https://github.com/0xC0000054/sc4-data-view-extensions, README) marks those that get a button, and the LTEXT
//    0x6A554AFD / 0x5C4DF200 + mode can have the caption. SC4SIM uses the same for its data view. No code copied.
// Confidence: probable (disassembly). Not yet tested in game.

#include "dataviews/DataViewReader.h"
#include "catalogue/CatalogueModel.h"
#include "catalogue/Exemplar.h"
#include "core/Locale.h"

#include "cGZPersistResourceKey.h"
#include "cIGZPersistResourceManager.h"
#include "GZServPtrs.h"

namespace
{
	using namespace DataViews;
	using Catalogue::Exemplar;

	constexpr uint32_t kExemplarType = 0x6534284A, kGroup = 0x690F693F, kFirstInstance = 0x4A0B6800;
	constexpr uint32_t kLastMode = 0xFF;
	constexpr uint32_t kLegendColours = 0x4A0B47F2, kLegendTexts = 0x4A0B47F3, kLegendTitle = 0x4A0B47F4, kExemplarName = 0x20;
	constexpr uint32_t kButtonCell = 0x5C4DF150, kCaptionGroup = 0x6A554AFD, kFirstCaption = 0x5C4DF200;
	// Captions of the buttons in the UI script 0x0B72F276.
	constexpr uint32_t kAllOff = 0x2A5E854F, kTraffic = 0x4A551C13, kDesirability = 0xCA8736DB;

	std::string TitleOf(const Exemplar& exemplar, uint32_t mode)
	{
		std::string name = Locale::GameText(exemplar.Number(kLegendTitle));
		if (name.empty()) name = Locale::GameText(kFirstCaption + mode, kCaptionGroup);
		return name.empty() ? DataViews::NameOf(exemplar.Text(kExemplarName, kExemplarName)) : name;
	}
}

DataViews::Data DataViews::Load()
{
	Data data;
	data.off = Locale::GameText(kAllOff);
	data.traffic = Locale::GameText(kTraffic);
	data.desirability = Locale::GameText(kDesirability);
	const cIGZPersistResourceManagerPtr resources;
	if (!resources) return data;
	for (uint32_t mode = 1; mode <= kLastMode; ++mode)
	{
		const cGZPersistResourceKey key(kExemplarType, kGroup, kFirstInstance + mode);
		if (!resources->TestForKey(key)) continue;
		const Exemplar exemplar(key);
		// Some data views of the game have no legend and no button: others show the same with one.
		if (!exemplar.IsValid() || (!exemplar.Has(kButtonCell) && exemplar.Number(kLegendTitle) == 0)) continue;
		std::vector<std::string> texts;
		for (const uint32_t text : exemplar.Numbers(kLegendTexts)) texts.push_back(text ? Locale::GameText(text) : std::string());
		data.views.push_back({ mode, TitleOf(exemplar, mode), LegendOf(exemplar.Numbers(kLegendColours), texts) });
	}
	Sort(data.views);
	return data;
}
