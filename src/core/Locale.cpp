#include "core/Locale.h"
#include "catalogue/CatalogueModel.h"

#include "cIGZString.h"
#include "cRZAutoRefCount.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

#include <Windows.h>

namespace
{
	// Group of the LTEXT of data/SC4Mosaic_Locale_*. The game adds the offset of its language.
	constexpr uint32_t kTextGroup = 0x55B8C902;
	constexpr uint32_t kGameTextGroup = 0x6A231EAA;

	void Load(uint32_t group, uint32_t instance, std::string& text)
	{
		cRZAutoRefCount<cIGZString> found;
		if (StringResourceManager::GetLocalizedString(StringResourceKey(group, instance), found) && found && found->Strlen() > 0)
			text.assign(found->ToChar(), found->Strlen());
	}

	wchar_t WindowsSeparator(LCTYPE type)
	{
		wchar_t text[8]{};
		return GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, type, text, 8) == 2 ? text[0] : L'\0';
	}
}

Population::NumberStyle Locale::WindowsNumberStyle()
{
	return Population::ChooseNumberStyle(WindowsSeparator(LOCALE_STHOUSAND), WindowsSeparator(LOCALE_SDECIMAL));
}

std::string Locale::FormatDate(uint32_t year, uint32_t month, uint32_t day)
{
	SYSTEMTIME time{};
	time.wYear = static_cast<WORD>(year);
	time.wMonth = static_cast<WORD>(month);
	time.wDay = static_cast<WORD>(day);
	wchar_t wide[64]{};
	char text[192]{};
	if (GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &time, L"d MMM yyyy", wide, 64, nullptr) == 0) return {};
	if (WideCharToMultiByte(CP_UTF8, 0, wide, -1, text, static_cast<int>(sizeof(text)), nullptr, nullptr) == 0) return {};
	return text;
}

void Locale::LoadText(uint32_t instance, std::string& text) { Load(kTextGroup, instance, text); }

std::string Locale::GameText(uint32_t instance)
{
	std::string text;
	Load(kGameTextGroup, instance, text);
	return Catalogue::OneLine(Catalogue::ToUtf8(text));
}
