#include "themes/ThemeReader.h"
#include "core/Log.h"
#include "icons/IconSet.h"

#include "cGZPersistResourceKey.h"
#include "cIGZPersistResourceKeyFilter.h"
#include "cIGZPersistResourceKeyList.h"
#include "cIGZPersistResourceManager.h"
#include "cIGZString.h"
#include "cRZAutoRefCount.h"
#include "cRZUnknown.h"
#include "GZServPtrs.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

namespace
{
	// A theme is an LTEXT of this group, with an Instance of its own. Its icons are LTEXT with the text of an SVG file, in the
	// group that is the Instance of the theme. tools/build_theme.py writes them.
	constexpr uint32_t kTextType = 0x2026960B;
	constexpr uint32_t kThemeGroup = 0xDFA10FE8;
	// Icons without a theme: they are there with every theme that has none of its own.
	constexpr uint32_t kIconGroup = 0x8F24023E;

	class ThemeFilter final : public cRZUnknown, public cIGZPersistResourceKeyFilter
	{
	public:
		bool QueryInterface(uint32_t riid, void** ppvObj) override
		{
			if (riid != GZIID_cIGZPersistResourceKeyFilter) return cRZUnknown::QueryInterface(riid, ppvObj);
			*ppvObj = static_cast<cIGZPersistResourceKeyFilter*>(this);
			AddRef();
			return true;
		}
		uint32_t AddRef() override { return cRZUnknown::AddRef(); }
		uint32_t Release() override { return cRZUnknown::Release(); }
		bool IsKeyIncluded(cGZPersistResourceKey const& key) override { return key.type == kTextType && key.group == kThemeGroup; }
	};

	// Without the language of the game: a theme has nothing to translate.
	std::string TextOf(uint32_t group, uint32_t instance)
	{
		cRZAutoRefCount<cIGZString> text;
		if (!StringResourceManager::GetString(StringResourceKey(group, instance), text) || !text) return {};
		return { text->ToChar(), text->Strlen() };
	}

	int ReplaceFrom(uint32_t group, IconSet& icons)
	{
		int replaced = 0;
		for (const std::string& name : icons.Names())
		{
			const std::string svg = TextOf(group, IconSet::InstanceOf(name));
			if (svg.empty()) continue;
			const std::string problem = icons.Replace(name, svg);
			if (problem.empty()) ++replaced;
			else Log::Write(Log::Level::Warning, "Theme, icon %s: %s. It is not used.", name.c_str(), problem.c_str());
		}
		return replaced;
	}
}

std::vector<Themes::Entry> Themes::ReadAll()
{
	const cIGZPersistResourceManagerPtr resources;
	cRZAutoRefCount<cIGZPersistResourceKeyList> keys;
	cRZAutoRefCount<ThemeFilter> filter(new ThemeFilter(), cRZAutoRefCount<ThemeFilter>::kAddRef);
	if (!resources || !resources->GetAvailableResourceList(keys.AsPPObj(), filter) || !keys) return {};
	std::vector<Entry> themes;
	for (uint32_t n = 0; n < keys->Size(); ++n)
	{
		const uint32_t id = keys->GetKey(n).instance;
		const std::string text = TextOf(kThemeGroup, id);
		if (text.empty()) continue;
		themes.push_back({ id, Theme::Parse(text) });
		const Theme::File& file = themes.back().file;
		Log::Write(Log::Level::Info, "Theme %s found: %s.", Written(id).c_str(), file.name.empty() ? "without a name" : file.name.c_str());
		for (const std::string& problem : file.problems) Log::Write(Log::Level::Warning, "Theme %s, %s", Written(id).c_str(), problem.c_str());
	}
	return themes;
}

void Themes::ReplaceIcons(IconSet& icons, uint32_t theme)
{
	const int common = ReplaceFrom(kIconGroup, icons);
	const int own = theme != kStandard ? ReplaceFrom(theme, icons) : 0;
	if (common + own > 0) Log::Write(Log::Level::Info, "Theme: %d icons of its own, %d without a theme.", own, common);
}
