#include "core/ThemeReader.h"
#include "core/Log.h"
#include "core/ThemeFile.h"

#include "cIGZString.h"
#include "cRZAutoRefCount.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

namespace
{
	// The LTEXT of a theme. All themes have the same IDs, so the game itself chooses: the plugin that it loads last.
	constexpr uint32_t kGroup = 0xDFA10FE8;
	constexpr uint32_t kInstance = 0x6E66DCCA;
}

std::string Theme::Use()
{
	cRZAutoRefCount<cIGZString> text;
	// Without the language of the game: a theme has nothing to translate.
	if (!StringResourceManager::GetString(StringResourceKey(kGroup, kInstance), text) || !text || text->Strlen() == 0) return {};
	const File file = Parse({ text->ToChar(), text->Strlen() });
	palette = file.palette;
	layout = file.layout;
	Log::Write(Log::Level::Info, "Theme: %s.", file.name.empty() ? "without a name" : file.name.c_str());
	for (const std::string& problem : file.problems) Log::Write(Log::Level::Warning, "Theme, %s", problem.c_str());
	return file.font;
}
