#ifndef BASE_WINDOW_MANAGER_H
#define BASE_WINDOW_MANAGER_H

#include "base_types.h"
#include "base_str.h"

typedef struct WM_Window
{
	u64	u64[1];
}	WM_Window;

typedef struct WM_Monitor
{
	u64	u64[1];
}	WM_Monitor;

typedef struct WM_MonitorArray
{
	WM_Monitor	*arr;
	u64		count;
}	WM_MonitorArray;

///////////////////
// Window functions

WM_Window		wm_window_open(Rng2F32 rect, String8 title);

#endif // !BASE_WINDOW_MANAGER_H
