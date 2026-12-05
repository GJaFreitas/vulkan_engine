#ifndef BASE_WINDOW_MANAGER_H
#define BASE_WINDOW_MANAGER_H

#include "base_types.h"
#include "base_str.h"

#include "window_manager_key_definitions.h"

typedef u32 WM_WindowFlags;
enum
{
	WM_WindowFlag_CustomBorder       = (1<<0),
	WM_WindowFlag_UseDefaultPosition = (1<<1),
};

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

typedef struct WM_SystemInfo
{
	f32	double_click_time;
	f32	caret_blink_time;
	f32	default_refresh_rate;
}	WM_SystemInfo;

typedef enum WM_Cursor
{
	WM_Cursor_Pointer,
	WM_Cursor_IBar,
	WM_Cursor_LeftRight,
	WM_Cursor_UpDown,
	WM_Cursor_DownRight,
	WM_Cursor_UpRight,
	WM_Cursor_UpDownLeftRight,
	WM_Cursor_HandPoint,
	WM_Cursor_Hidden,
	WM_Cursor_Disabled,
	WM_Cursor_COUNT,
}	WM_Cursor;

typedef u32 WM_Modifiers;
enum
{
	WM_Modifier_Ctrl  = (1<<0),
	WM_Modifier_Shift = (1<<1),
	WM_Modifier_Alt   = (1<<2),
};

typedef enum WM_EventKind
{
	WM_EventKind_Null,
	WM_EventKind_Press,
	WM_EventKind_Release,
	WM_EventKind_MouseMove,
	WM_EventKind_Text,
	WM_EventKind_Scroll,
	WM_EventKind_WindowLoseFocus,
	WM_EventKind_WindowGainFocus,
	WM_EventKind_WindowClose,
	WM_EventKind_WindowResize,
	WM_EventKind_FileDrop,
	WM_EventKind_Wakeup,
	WM_EventKind_COUNT
}	WM_EventKind;

typedef struct WM_Event	WM_Event;
struct WM_Event
{
	WM_Event	*next;
	WM_Event	*prev;
	u64		timestamp_us;
	WM_Window	window;
	WM_EventKind	kind;
	WM_Modifiers	modifiers;
	WM_Key		key;
	bool		is_repeat;
	u32		character;
	u32		repeat_count;
	Vec2F32		pos;		// Mouse pos
	Vec2F32		delta;		// Scroll delta
	String8List	strings;	// File drops
};

typedef struct WM_EventList
{
	u64 count;
	WM_Event *first;
	WM_Event *last;
}	WM_EventList;

/////////////////
// Window helpers

WM_Window	wm_window_zero(void);
bool		wm_window_match(WM_Window a, WM_Window b);
bool		wm_monitor_match(WM_Monitor a, WM_Monitor b);

///////////////////
// Window functions

////////////////////////////////
//~ Initialization & System Info

void          wm_init(void);
WM_SystemInfo *wm_get_system_info(void);

////////////////////////////////
//~ Clipboards

void          wm_set_clipboard_text(String8 string);
String8       wm_get_clipboard_text(Arena *arena);

////////////////////////////////
//~ Windows

WM_Window     wm_window_open(Rng2F32 rect, WM_WindowFlags window_flags, String8 title);
void          wm_window_close(WM_Window handle);
void          wm_window_first_paint(WM_Window handle);
bool          wm_window_require_first_paint(WM_Window handle);
void          wm_window_set_title(WM_Window handle, String8 title);
void          wm_window_focus(WM_Window handle);
bool          wm_window_is_focused(WM_Window handle);
void          wm_window_bring_to_front(WM_Window handle);
void          wm_window_set_fullscreen(WM_Window handle, bool fullscreen);
bool          wm_window_is_fullscreen(WM_Window handle);
void          wm_window_set_maximized(WM_Window handle, bool maximized);
bool          wm_window_is_maximized(WM_Window handle);
void          wm_window_set_minimized(WM_Window handle, bool minimized);
bool          wm_window_is_minimized(WM_Window handle);
Rng2F32       wm_client_rect_from_window(WM_Window handle);

////////////////////////////////
//~ Input & Events

WM_EventList  wm_get_events(Arena *arena, bool wait);
bool          wm_key_is_down(WM_Key key);
Vec2F32       wm_mouse_from_window(WM_Window handle);
void          wm_window_set_relative_mouse(WM_Window handle, bool enabled);

#endif // !BASE_WINDOW_MANAGER_H
