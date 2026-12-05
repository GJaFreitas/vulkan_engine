#ifndef LNX_WINDOW_MANAGER
#define LNX_WINDOW_MANAGER

#include "base_arena.h"
#include "base_core.h"
#include "base_thread_ctx.h"
#include "linux_base.h"
#include "window_manager.h"

#undef internal
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <X11/extensions/sync.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/XInput2.h>
#include <X11/extensions/sync.h>
#include <X11/keysym.h>
#include <X11/keysymdef.h>
#include <poll.h>
#include <sys/eventfd.h>
#define internal static

typedef struct LNX_WM_Window	LNX_WM_Window;
struct LNX_WM_Window
{
	LNX_WM_Window	*next;
	LNX_WM_Window	*prev;
	Window		window;

	XIC		xic;
	XID		counter_xid;
	u64		counter_value;

	bool		custom_border;

	bool		is_mapped;
	bool		pending_focus;

	Rng2F32		last_synced_rect;

	bool		relative_mouse_enabled;
	bool		text_input_enabled;

	Vec2F32		last_mouse_pos;
	WM_Cursor	last_cursor;
	bool		is_maximized;
	bool		is_minimized;
	bool		is_fullscreen;
	bool		needs_first_paint;

	PointerBarrier	barriers[4];

	bool		waiting_for_resize;
};

typedef struct LNX_WM_State
{
	Arena		*arena;
	Display		*display;
	Window		global_invisible_window;
	Time		last_event_time;

	LNX_WM_Window	*first_window;
	LNX_WM_Window	*last_window;
	LNX_WM_Window	*free_window;

	LNX_WM_Window	*focused_window;

	Arena		*clipboard_arena;
	Atom		clipboard;
	Atom		targets;
	Atom		utf8_string;
	Atom		wm_delete_window_atom;
	Atom		wm_sync_request_atom;
	Atom		wm_sync_request_counter_atom;
	Atom		net_active_window_atom;
	Atom		net_wm_moveresize_atom;
	Atom		net_wm_state_atom;
	Atom		net_wm_state_fullscreen_atom;
	Atom		net_wm_state_maximized_vert_atom;
	Atom		net_wm_state_maximized_horz_atom;
	Atom		net_wm_state_hidden_atom;
	Atom		wm_state_atom;

	String8		clipboard_text;

	XIM		xim;

	WM_SystemInfo	gfx_info;

	Cursor		cursors[WM_Cursor_COUNT];
	WM_Modifiers	modifier_state;

	int		wakeup_fd;

	long		*icon_image_data;
	u64		icon_image_data_count;

	int		xi_opcode;
	u64 key_down_state[(WM_Key_COUNT+63)/64];
}	LNX_WM_State;

Display * lnx_wm_display(void);
Window lnx_wm_x11_window(WM_Window handle);

#endif // !LNX_WINDOW_MANAGER
