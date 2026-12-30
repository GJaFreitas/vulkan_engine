#include "window_manager.h"

// Helpers

WM_Window	wm_window_zero(void)
{
	WM_Window result = {0};
	return result;
}

bool	wm_window_match(WM_Window a, WM_Window b)
{
	bool result = MemoryMatchStruct(&a, &b);
	return result;
}

bool	wm_monitor_match(WM_Monitor a, WM_Monitor b)
{
	bool result = MemoryMatchStruct(&a, &b);
	return result;
}
