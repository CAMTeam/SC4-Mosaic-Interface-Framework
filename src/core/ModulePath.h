// Paths of files that sit next to SC4Mosaic.dll.
#pragma once
#include <filesystem>

namespace ModulePath
{
	// Empty when Windows cannot tell where the DLL is.
	std::filesystem::path NextToDll(const wchar_t* fileName);
}
