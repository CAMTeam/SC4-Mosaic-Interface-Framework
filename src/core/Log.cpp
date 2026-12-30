#include "core/Log.h"
#include "core/ModulePath.h"

#include <cstdarg>
#include <cstdio>
#include <share.h>

namespace
{
	std::FILE* file = nullptr;
}

void Log::Open()
{
	if (file) return;
	const std::filesystem::path path = ModulePath::NextToDll(L"SC4Mosaic.log");
	// Deny writes only, so a text editor can read the log while the game runs.
	if (!path.empty()) file = _wfsopen(path.c_str(), L"w", _SH_DENYWR);
}

void Log::Write(Level level, const char* format, ...)
{
	if (!file) return;
	static const char* const names[] = { "INFO", "WARNING", "ERROR" };
	std::fprintf(file, "[%s] ", names[static_cast<int>(level)]);
	va_list args;
	va_start(args, format);
	std::vfprintf(file, format, args);
	va_end(args);
	std::fputc('\n', file);
	std::fflush(file);
}
