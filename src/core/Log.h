// SC4Mosaic.log, next to the DLL. Same behaviour as the log of SC4SIM.dll.
#pragma once

namespace Log
{
	enum class Level { Info, Warning, Error };

	void Open();
	void Write(Level level, const char* format, ...);
}
