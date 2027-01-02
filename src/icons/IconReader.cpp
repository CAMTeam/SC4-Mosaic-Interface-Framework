#include "icons/IconReader.h"
#include "core/Log.h"
#include "icons/IconSet.h"

#include "cIGZString.h"
#include "cRZAutoRefCount.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

#include <string>

namespace
{
	// Every icon is an LTEXT with the text of an SVG file. All themes have the same IDs, so the game itself chooses: the plugin
	// that it loads last. tools/build_theme.py writes them.
	constexpr uint32_t kGroup = 0x8F24023E;
}

void IconReader::UseIconsOfTheme(IconSet& icons)
{
	int replaced = 0;
	for (const std::string& name : icons.Names())
	{
		cRZAutoRefCount<cIGZString> text;
		if (!StringResourceManager::GetString(StringResourceKey(kGroup, IconSet::InstanceOf(name)), text) || !text || text->Strlen() == 0) continue;
		const std::string problem = icons.Replace(name, std::string(text->ToChar(), text->Strlen()));
		if (problem.empty()) ++replaced;
		else Log::Write(Log::Level::Warning, "Theme, icon %s: %s. MOSAIC's own is used.", name.c_str(), problem.c_str());
	}
	if (replaced > 0) Log::Write(Log::Level::Info, "Theme: %d icons.", replaced);
}
