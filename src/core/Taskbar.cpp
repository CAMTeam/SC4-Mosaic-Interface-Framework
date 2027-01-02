#include "core/Taskbar.h"

#include <Windows.h>

float Taskbar::HeightBelow(void* window)
{
	MONITORINFO screen{ sizeof(MONITORINFO) };
	if (!GetMonitorInfoW(MonitorFromWindow(static_cast<HWND>(window), MONITOR_DEFAULTTOPRIMARY), &screen)) return 0.0f;
	return static_cast<float>(screen.rcMonitor.bottom - screen.rcWork.bottom);
}
