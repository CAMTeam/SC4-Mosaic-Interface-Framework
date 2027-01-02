#include "core/Settings.h"
#include "core/ModulePath.h"

#include <Windows.h>
#include <cwchar>
#include <string>

namespace
{
	constexpr const wchar_t* kFile = L"SC4Mosaic.ini";
	// What the player chooses in the game. Not in the file above: an update of MOSAIC replaces that one.
	constexpr const wchar_t* kChoicesFile = L"SC4Mosaic_Choices.ini";
	constexpr const wchar_t* kThemeSection = L"Theme";
	constexpr const wchar_t* kThemeKey = L"Chosen";
	constexpr const wchar_t* kBarsSection = L"Bars";
	constexpr const wchar_t* kBarsKey = L"Position";

	std::wstring Read(const std::filesystem::path& ini, const wchar_t* section, const wchar_t* key, const wchar_t* fallback)
	{
		wchar_t value[32]{};
		GetPrivateProfileStringW(section, key, fallback, value, static_cast<DWORD>(std::size(value)), ini.c_str());
		return value;
	}

	std::string ReadChoice(const wchar_t* section, const wchar_t* key)
	{
		std::string choice;
		for (const wchar_t letter : Read(ModulePath::NextToDll(kChoicesFile), section, key, L"")) choice += letter < 128 ? static_cast<char>(letter) : '?';
		return choice;
	}

	bool SaveChoice(const wchar_t* section, const wchar_t* key, const std::string& choice)
	{
		const std::filesystem::path ini = ModulePath::NextToDll(kChoicesFile);
		return !ini.empty() && WritePrivateProfileStringW(section, key, std::wstring(choice.begin(), choice.end()).c_str(), ini.c_str());
	}

	bool ReadBool(const std::filesystem::path& ini, const wchar_t* section, const wchar_t* key, bool fallback)
	{
		const std::wstring value = Read(ini, section, key, fallback ? L"true" : L"false");
		if (_wcsicmp(value.c_str(), L"true") == 0 || value == L"1") return true;
		if (_wcsicmp(value.c_str(), L"false") == 0 || value == L"0") return false;
		return fallback;
	}

	float ReadScale(const std::filesystem::path& ini, float fallback)
	{
		constexpr float smallest = 0.5f;
		constexpr float largest = 4.0f;
		const float value = std::wcstof(Read(ini, L"SC4Mosaic", L"Scale", L"auto").c_str(), nullptr);
		return value >= smallest && value <= largest ? value : fallback; // "auto" reads as 0
	}
}

bool Settings::SaveTheme(const std::string& theme) { return SaveChoice(kThemeSection, kThemeKey, theme); }
bool Settings::SaveBars(const std::string& bars) { return SaveChoice(kBarsSection, kBarsKey, bars); }

Settings Settings::Load()
{
	Settings settings;
	const std::filesystem::path ini = ModulePath::NextToDll(kFile);
	if (ini.empty()) return settings;
	settings.scale = ReadScale(ini, settings.scale);
	settings.cityInterfaceEnabled = ReadBool(ini, L"CityInterface", L"Enabled", settings.cityInterfaceEnabled);
	settings.regionInterfaceEnabled = ReadBool(ini, L"RegionInterface", L"Enabled", settings.regionInterfaceEnabled);
	settings.populationPanelEnabled = ReadBool(ini, L"PopulationPanel", L"Enabled", settings.populationPanelEnabled);
	settings.populationPanelStartsOpen = ReadBool(ini, L"PopulationPanel", L"StartOpen", settings.populationPanelStartsOpen);
	settings.theme = ReadChoice(kThemeSection, kThemeKey);
	settings.bars = ReadChoice(kBarsSection, kBarsKey);
	return settings;
}
