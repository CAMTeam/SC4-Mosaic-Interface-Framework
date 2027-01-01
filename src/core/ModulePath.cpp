#include "core/ModulePath.h"

#include <Windows.h>

EXTERN_C IMAGE_DOS_HEADER __ImageBase;

std::filesystem::path ModulePath::NextToDll(const wchar_t* fileName)
{
	wchar_t path[MAX_PATH]{};
	const DWORD length = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), path, MAX_PATH);
	if (length == 0 || length == MAX_PATH) return {};
	return std::filesystem::path(path).replace_filename(fileName);
}
