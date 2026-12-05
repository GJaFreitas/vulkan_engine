#include "linux_window_manager.h"
#include "base_core.h"
#include "window_manager.h"
#include <X11/X.h>
#include <X11/Xlib.h>
#include <unistd.h>
#include <errno.h>

#ifndef _NET_WM_MOVERESIZE_SIZE_TOPLEFT
#define _NET_WM_MOVERESIZE_SIZE_TOPLEFT      0
#define _NET_WM_MOVERESIZE_SIZE_TOP          1
#define _NET_WM_MOVERESIZE_SIZE_TOPRIGHT     2
#define _NET_WM_MOVERESIZE_SIZE_RIGHT        3
#define _NET_WM_MOVERESIZE_SIZE_BOTTOMRIGHT  4
#define _NET_WM_MOVERESIZE_SIZE_BOTTOM       5
#define _NET_WM_MOVERESIZE_SIZE_BOTTOMLEFT   6
#define _NET_WM_MOVERESIZE_SIZE_LEFT         7
#define _NET_WM_MOVERESIZE_MOVE             8
#define _NET_WM_MOVERESIZE_SIZE_KEYBOARD    9
#define _NET_WM_MOVERESIZE_MOVE_KEYBOARD    10
#define _NET_WM_MOVERESIZE_CANCEL           11
#endif

internal LNX_WM_State	*lnx_wm_state;
global WM_Key lnx_x11_keycode_to_wm_key[256];

internal WM_Key		lnx_wm_key_from_base_keysym(KeySym ks);
internal void		lnx_wm_rebuild_keycode_map(Display *dpy);
internal WM_Modifiers	lnx_wm_recompute_modifiers(void);
internal void		lnx_wm_release_relative_mouse(Display *dpy, LNX_WM_Window *window);
internal void		lnx_wm_acquire_relative_mouse(Display *dpy, LNX_WM_Window *window);
internal void		lnx_wm_apply_focus(LNX_WM_Window *w);

//////////
// Helpers

LNX_WM_Window	*lnx_window_from_x11window(Window window)
{
	LNX_WM_Window *result = 0;
	for(LNX_WM_Window *w = lnx_wm_state->first_window; w != 0; w = w->next)
	{
		if(w->window == window)
		{
			result = w;
			break;
		}
	}
	return result;
}

Display * lnx_wm_display(void)
{
	Assert(lnx_wm_state != 0);
	return lnx_wm_state->display;
}

Window lnx_wm_x11_window(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return None; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	return w->window;
}

///////////////////
// Window functions

void	wm_init(void)
{
	Arena	*arena = arena_alloc();
	lnx_wm_state = push_array(arena, LNX_WM_State, 1);
	lnx_wm_state->arena = arena;
	lnx_wm_state->display = XOpenDisplay(0);
	lnx_wm_state->global_invisible_window = XCreateWindow(lnx_wm_state->display, XDefaultRootWindow(lnx_wm_state->display), -1, -1, 1, 1, 0, 0, 0, 0, 0, 0);
	lnx_wm_state->clipboard_arena = arena_alloc();
	/*
	 * In X11, an Atom is a 32-bit integer ID stored on the X server that
	 * maps to a unique string name. Instead of sending raw strings like
	 * "WM_DELETE_WINDOW" over the socket in every event packet, X11
	 * clients and the Window Manager exchange lightweight 32-bit Atom IDs.
	*/
	lnx_wm_state->clipboard                        = XInternAtom(lnx_wm_state->display, "CLIPBOARD", 0);
	lnx_wm_state->targets                          = XInternAtom(lnx_wm_state->display, "TARGETS", 0);
	lnx_wm_state->utf8_string                      = XInternAtom(lnx_wm_state->display, "UTF8_STRING", 0);
	lnx_wm_state->wm_delete_window_atom            = XInternAtom(lnx_wm_state->display, "WM_DELETE_WINDOW", 0);
	lnx_wm_state->wm_sync_request_atom             = XInternAtom(lnx_wm_state->display, "_NET_WM_SYNC_REQUEST", 0);
	lnx_wm_state->wm_sync_request_counter_atom     = XInternAtom(lnx_wm_state->display, "_NET_WM_SYNC_REQUEST_COUNTER", 0);
	lnx_wm_state->net_active_window_atom           = XInternAtom(lnx_wm_state->display, "_NET_ACTIVE_WINDOW", 0);
	lnx_wm_state->net_wm_moveresize_atom           = XInternAtom(lnx_wm_state->display, "_NET_WM_MOVERESIZE", 0);
	lnx_wm_state->wm_state_atom                    = XInternAtom(lnx_wm_state->display, "WM_STATE", 0);
	lnx_wm_state->net_wm_state_atom                = XInternAtom(lnx_wm_state->display, "_NET_WM_STATE", 0);
	lnx_wm_state->net_wm_state_fullscreen_atom     = XInternAtom(lnx_wm_state->display, "_NET_WM_STATE_FULLSCREEN", 0);
	lnx_wm_state->net_wm_state_maximized_vert_atom = XInternAtom(lnx_wm_state->display, "_NET_WM_STATE_MAXIMIZED_VERT", 0);
	lnx_wm_state->net_wm_state_maximized_horz_atom = XInternAtom(lnx_wm_state->display, "_NET_WM_STATE_MAXIMIZED_HORZ", 0);

	// Extension for raw input handling
	{
		int xi_opcode = 0;
		int xi_event  = 0;
		int xi_error  = 0;
		if(XQueryExtension(lnx_wm_state->display, "XInputExtension", &xi_opcode, &xi_event, &xi_error))
		{
			int major = 2, minor = 0;
			if(XIQueryVersion(lnx_wm_state->display, &major, &minor) == Success)
			{
				lnx_wm_state->xi_opcode = xi_opcode;
				XIEventMask em = {0};
				unsigned char mask[XIMaskLen(XI_RawMotion)] = {0};
				XISetMask(mask, XI_RawMotion);
				em.deviceid = XIAllMasterDevices;
				em.mask_len = sizeof(mask);
				em.mask     = mask;
				XISelectEvents(lnx_wm_state->display, DefaultRootWindow(lnx_wm_state->display), &em, 1);
			}
		}
	}

	// Keymap precomputation
	{
		lnx_wm_rebuild_keycode_map(lnx_wm_state->display);

		// Enable detectable auto-repeat so held keys emit repeated KeyPress without fake KeyRelease
		Bool detectable_repeat = False;
		XkbSetDetectableAutoRepeat(lnx_wm_state->display, True, &detectable_repeat);
	}

	// Open input method to translate dead keys and IME compositions into
	// UTF-8 text for UI
	lnx_wm_state->xim = XOpenIM(lnx_wm_state->display, 0, 0, 0);

	lnx_wm_state->gfx_info.double_click_time = 0.5f;
	lnx_wm_state->gfx_info.caret_blink_time = 0.5f;
	lnx_wm_state->gfx_info.default_refresh_rate = 60.f;

	// Get default refresh rate
	{
		XRRScreenResources *res = XRRGetScreenResourcesCurrent(lnx_wm_state->display, DefaultRootWindow(lnx_wm_state->display));
		for (i32 idx = 0; idx < (res->noutput); idx += 1)
		{
			XRROutputInfo *out_info = XRRGetOutputInfo(lnx_wm_state->display, res, res->outputs[idx]);
			if(out_info && out_info->connection == RR_Connected && out_info->crtc != None)
			{
				XRRCrtcInfo *crtc_info = XRRGetCrtcInfo(lnx_wm_state->display, res, out_info->crtc);
				if(crtc_info)
				{
					for (i32 mode_idx = 0; mode_idx < (res->nmode); mode_idx += 1)
					{
						if(res->modes[mode_idx].id == crtc_info->mode)
						{
							XRRModeInfo *mode_info = &res->modes[mode_idx];
							if(mode_info->vTotal != 0 && mode_info->hTotal != 0)
							{
								lnx_wm_state->gfx_info.default_refresh_rate = (f32)mode_info->dotClock / ((f32)mode_info->hTotal * (f32)mode_info->vTotal);
								break;
							}
						}
					}
					XRRFreeCrtcInfo(crtc_info);
				}
				XRRFreeOutputInfo(out_info);
			}
		}
		XRRFreeScreenResources(res);
		if(lnx_wm_state->gfx_info.default_refresh_rate == 0) {
			lnx_wm_state->gfx_info.default_refresh_rate = 60.f;
		}
	}

	// Cursors
	{
		// WM_Cursor_Pointer stays None (0) so it inherits the user's system theme pointer
		lnx_wm_state->cursors[WM_Cursor_Pointer] = None;

		struct
		{
			WM_Cursor cursor;
			unsigned int id;
		}
		map[] =
		{
			{WM_Cursor_IBar,            XC_xterm},
			{WM_Cursor_LeftRight,       XC_sb_h_double_arrow},
			{WM_Cursor_UpDown,          XC_sb_v_double_arrow},
			{WM_Cursor_DownRight,       XC_bottom_right_corner},
			{WM_Cursor_UpRight,         XC_top_right_corner},
			{WM_Cursor_UpDownLeftRight, XC_fleur},
			{WM_Cursor_HandPoint,       XC_hand1},
			{WM_Cursor_Disabled,        XC_X_cursor},
		};
		for (u64 idx = 0; idx < ArrayCount(map); idx += 1)
		{
			lnx_wm_state->cursors[map[idx].cursor] = XCreateFontCursor(lnx_wm_state->display, map[idx].id);
		}

		// WM_Cursor_Hidden uses a 1x1 blank pixmap cursor
		char blank_data[1] = {0};
		XColor dummy_color = {0};
		Pixmap blank_pixmap = XCreateBitmapFromData(lnx_wm_state->display, lnx_wm_state->global_invisible_window, blank_data, 1, 1);
		lnx_wm_state->cursors[WM_Cursor_Hidden] = XCreatePixmapCursor(lnx_wm_state->display, blank_pixmap, blank_pixmap, &dummy_color, &dummy_color, 0, 0);
		XFreePixmap(lnx_wm_state->display, blank_pixmap);
	}

	// XSync
	{
		int sync_ev = 0, sync_err = 0;
		XSyncInitialize(lnx_wm_state->display, &sync_ev, &sync_err);
	}

	lnx_wm_state->wakeup_fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
}

WM_SystemInfo	*wm_get_system_info(void)
{
	return &lnx_wm_state->gfx_info;
}

void	wm_set_clipboard_text(String8 string)
{
	arena_clear(lnx_wm_state->clipboard_arena);
	lnx_wm_state->clipboard_text = str8_copy(lnx_wm_state->clipboard_arena, string);
	XSetSelectionOwner(lnx_wm_state->display, lnx_wm_state->clipboard, lnx_wm_state->global_invisible_window, CurrentTime);
}

String8		wm_get_clipboard_text(Arena *arena)
{
	Atom type = 0;
	int fmt = 0;
	u64 num_items = 0, bytes_left = 0;
	u8 *data = 0;
	Display *dpy = lnx_wm_state->display;
	int result = XGetWindowProperty(dpy, lnx_wm_state->global_invisible_window, lnx_wm_state->clipboard, 0, MB(256), False, lnx_wm_state->utf8_string, &type, &fmt, &num_items, &bytes_left, &data);
	if(result == Success && fmt == 8 && data != 0)
	{
		arena_clear(lnx_wm_state->clipboard_arena);
		lnx_wm_state->clipboard_text = str8_copy(lnx_wm_state->clipboard_arena, str8(data, num_items));
		XFree(data);
		XDeleteProperty(dpy, lnx_wm_state->global_invisible_window, lnx_wm_state->clipboard);
	}
	String8 clipboard_text = str8_copy(arena, lnx_wm_state->clipboard_text);
	return clipboard_text;
}

WM_Window	wm_window_open(Rng2F32 rect, WM_WindowFlags window_flags, String8 title)
{
	Vec2F32	resolution = dim_2f32(rect);

	// Acquire window
	LNX_WM_Window	*w = lnx_wm_state->free_window;
	if (w) {
		SLLStackPop(lnx_wm_state->free_window);
	} else {
		w = push_array_no_zero(lnx_wm_state->arena, LNX_WM_Window, 1);
	}
	MemoryZeroStruct(w);
	DLLPushBack(lnx_wm_state->first_window, lnx_wm_state->last_window, w);
	w->last_synced_rect = r2f32p(0.f, 0.f, resolution.x, resolution.y);

	w->window = XCreateWindow(
		lnx_wm_state->display,
		XDefaultRootWindow(lnx_wm_state->display),
		0, 0,
		resolution.x, resolution.y,
		0,                  // border_width
		CopyFromParent,     // depth (0)
		InputOutput,        // class
		CopyFromParent,     // visual (0)
		0,                  // attr_mask (0)
		0                   // attributes (NULL)
	);
	XSelectInput(lnx_wm_state->display, w->window,
	      PropertyChangeMask|
	      PointerMotionMask|
	      ButtonPressMask|
	      ButtonReleaseMask|
	      KeyPressMask|
	      KeyReleaseMask|
	      StructureNotifyMask|
	      FocusChangeMask);
	// Dont paint over resized windows to avoid flickering
	XSetWindowBackgroundPixmap(lnx_wm_state->display, w->window, None);
	// Which protocols we handle ourselves instead of leaving it up to the
	// window manager
	Atom protocols[] = {
		lnx_wm_state->wm_delete_window_atom,
		lnx_wm_state->wm_sync_request_atom,
	};
	XSetWMProtocols(lnx_wm_state->display, w->window, protocols, ArrayCount(protocols));
	{
		XSyncValue initial_value;
		XSyncIntToValue(&initial_value, 0);
		w->counter_xid = XSyncCreateCounter(lnx_wm_state->display, initial_value);
	}
	XChangeProperty(lnx_wm_state->display, w->window, lnx_wm_state->wm_sync_request_counter_atom, XA_CARDINAL, 32, PropModeReplace, (u8 *)&w->counter_xid, 1);

	// set icon
	if (lnx_wm_state->icon_image_data_count != 0) {
		Atom net_wm_icon = XInternAtom(lnx_wm_state->display, "_NET_WM_ICON", 0);
		XChangeProperty(lnx_wm_state->display, w->window, net_wm_icon, XA_CARDINAL, 32, PropModeReplace, (u8 *)lnx_wm_state->icon_image_data, lnx_wm_state->icon_image_data_count);
		XFlush(lnx_wm_state->display);
	}

	// set window class
	{
		XClassHint *class_hints = XAllocClassHint();
		class_hints->res_name = "my_engine";
		class_hints->res_class = "MY_ENGINE";
		XSetClassHint(lnx_wm_state->display, w->window, class_hints);
		XFree(class_hints);
	}

	w->xic = XCreateIC(lnx_wm_state->xim,
		    XNInputStyle, XIMPreeditNothing|XIMStatusNothing,
		    XNClientWindow, w->window,
		    XNFocusWindow, w->window,
		    NULL);

	// attach window name
	Temp scratch = scratch_begin(0, 0);
	String8 title_copy = push_str8_copy(scratch.arena, title);
	XStoreName(lnx_wm_state->display, w->window, (char *)title_copy.str);
	scratch_end(scratch);

	// set custom window border info
	if(window_flags & WM_WindowFlag_CustomBorder)
	{
		w->custom_border = 1;
		typedef struct Hints Hints;
		struct Hints
		{
			u32 flags;
			u32 functions;
			u32 decorations;
			i32 inputMode;
			u32 status;
		};
		Hints hints = {.flags = 2, .decorations = 0};
		Atom property = XInternAtom(lnx_wm_state->display, "_MOTIF_WM_HINTS", 1);
		if(property != None)
		{
			XChangeProperty(lnx_wm_state->display, w->window, property, property, 32, PropModeReplace, (unsigned char *)&hints, 5);
		}
	}

	w->needs_first_paint = true;
	WM_Window handle = {(u64)w};
	return handle;
}

void	wm_window_close(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	lnx_wm_release_relative_mouse(lnx_wm_state->display, w);

	if (lnx_wm_state->focused_window == w) {
		lnx_wm_state->focused_window = 0;
	}

	// Destroy X11 server/client resources attached to this window
	if(w->xic != 0)
	{
		XDestroyIC(w->xic);
	}
	if(w->counter_xid != None)
	{
		XSyncDestroyCounter(lnx_wm_state->display, w->counter_xid);
	}
	if(w->window != None)
	{
		XDestroyWindow(lnx_wm_state->display, w->window);
	}
	XFlush(lnx_wm_state->display);

	DLLRemove(lnx_wm_state->first_window, lnx_wm_state->last_window, w);
	SLLStackPush(lnx_wm_state->free_window, w);
}

bool wm_window_is_focused(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return 0; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	return lnx_wm_state->focused_window == w;
}

bool wm_window_is_fullscreen(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return 0; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	return w->is_fullscreen;
}

enum
{
	LNX_NET_WM_STATE_REMOVE = 0,
	LNX_NET_WM_STATE_ADD    = 1,
	LNX_NET_WM_STATE_TOGGLE = 2,
};

internal void lnx_wm_send_net_wm_state(LNX_WM_Window *w, long action, Atom prop1, Atom prop2)
{
	Display *dpy = lnx_wm_state->display;
	XEvent ev = {0};
	ev.xclient.type         = ClientMessage;
	ev.xclient.send_event   = True;
	ev.xclient.display      = dpy;
	ev.xclient.window       = w->window;
	ev.xclient.message_type = lnx_wm_state->net_wm_state_atom;
	ev.xclient.format       = 32;
	ev.xclient.data.l[0]    = action;
	ev.xclient.data.l[1]    = (long)prop1;
	ev.xclient.data.l[2]    = (long)prop2;
	ev.xclient.data.l[3]    = 1; // source indication: 1 = normal application

	XSendEvent(dpy, DefaultRootWindow(dpy), False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
}

void wm_window_set_fullscreen(WM_Window handle, bool fullscreen)
{
	if(wm_window_match(handle, wm_window_zero())) { return; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	bool want = (fullscreen != 0);
	if(w->is_fullscreen == want) { return; }

	w->is_fullscreen = want;
	lnx_wm_send_net_wm_state(
		w,
		want ? LNX_NET_WM_STATE_ADD : LNX_NET_WM_STATE_REMOVE,
		lnx_wm_state->net_wm_state_fullscreen_atom,
		None
	);
	XFlush(lnx_wm_state->display);
}

bool wm_window_is_maximized(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return 0; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	return w->is_maximized;
}

void wm_window_set_maximized(WM_Window handle, bool maximized)
{
	if(wm_window_match(handle, wm_window_zero())) { return; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	bool want = (maximized != 0);
	if(w->is_maximized == want) { return; }

	w->is_maximized = want;
	lnx_wm_send_net_wm_state(
		w,
		want ? LNX_NET_WM_STATE_ADD : LNX_NET_WM_STATE_REMOVE,
		lnx_wm_state->net_wm_state_maximized_vert_atom,
		lnx_wm_state->net_wm_state_maximized_horz_atom
	);
	XFlush(lnx_wm_state->display);
}

bool wm_window_is_minimized(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return 0; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	return w->is_minimized;
}

void wm_window_set_minimized(WM_Window handle, bool minimized)
{
	if(wm_window_match(handle, wm_window_zero())) { return; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	Display *dpy = lnx_wm_state->display;
	bool want = (minimized != 0);
	if(w->is_minimized == want) { return; }

	w->is_minimized = want;
	if(want)
	{
		// ICCCM standard way to iconify/minimize a top-level window
		XIconifyWindow(dpy, w->window, DefaultScreen(dpy));
	}
	else
	{
		XMapWindow(dpy, w->window);
		lnx_wm_apply_focus(w);
	}
	XFlush(lnx_wm_state->display);
}

void wm_window_bring_to_front(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	XRaiseWindow(lnx_wm_state->display, w->window);
	XFlush(lnx_wm_state->display);
}

void	wm_window_set_title(WM_Window handle, String8 title)
{
	if(wm_window_match(handle, wm_window_zero())) {return;}
	Temp scratch = scratch_begin(0, 0);
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	String8 title_copy = push_str8_copy(scratch.arena, title);
	XStoreName(lnx_wm_state->display, w->window, (char *)title_copy.str);
	scratch_end(scratch);
}

bool          wm_window_require_first_paint(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) {return 0;}
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	return w->needs_first_paint;
}

void	wm_window_first_paint(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) {return;}
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	XMapWindow(lnx_wm_state->display, w->window);
	XFlush(lnx_wm_state->display);
	w->needs_first_paint = false;
}

internal void lnx_wm_apply_focus(LNX_WM_Window *w)
{
	Display *dpy = lnx_wm_state->display;
	Window root = XDefaultRootWindow(dpy);
	Time timestamp = lnx_wm_state->last_event_time ? lnx_wm_state->last_event_time : CurrentTime;
	// 1. Ask EWMH Window Manager (GNOME/KDE/XFCE) to raise & activate the window
	if(lnx_wm_state->net_active_window_atom != None)
	{
		XEvent ev = {0};
		ev.xclient.type         = ClientMessage;
		ev.xclient.serial       = 0;
		ev.xclient.send_event   = True;
		ev.xclient.display      = dpy;
		ev.xclient.window       = w->window;
		ev.xclient.message_type = lnx_wm_state->net_active_window_atom;
		ev.xclient.format       = 32;
		ev.xclient.data.l[0]    = 1; // Source indication: 1 = normal application
		ev.xclient.data.l[1]    = timestamp;
		ev.xclient.data.l[2]    = 0; // Currently active window (optional)

		XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
	}
	if (w->relative_mouse_enabled) {
		lnx_wm_acquire_relative_mouse(dpy, w);
	}
	// 2. Fallback for minimal/tiling WMs (i3, dwm, openbox) that rely on raw XSetInputFocus
	XSetInputFocus(dpy, w->window, RevertToPointerRoot, timestamp);
	XFlush(dpy);
	lnx_wm_state->focused_window = w;
}

void	wm_window_focus(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return; }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];

	if(!w->is_mapped)
	{
		w->pending_focus = 1;
		return;
	}

	lnx_wm_apply_focus(w);
}

bool	wm_key_is_down(WM_Key key)
{
	bool result = !!(lnx_wm_state->key_down_state[key/64] & (1ull<<(key%64)));
	return result;
}

internal WM_Event	*wm_event_list_push_new(Arena *arena, WM_EventList *list, WM_EventKind kind)
{
  WM_Event *event = push_array(arena, WM_Event, 1);
  DLLPushBack(list->first, list->last, event);
  list->count += 1;
  event->kind = kind;
  return event;
}

internal WM_Key	lnx_wm_key_from_base_keysym(KeySym ks)
{
	WM_Key result = WM_Key_Null;
	switch(ks)
	{
		default: {} break;

		//- Letters (column 0 is lowercase)
		case XK_a: { result = WM_Key_A; } break;
		case XK_b: { result = WM_Key_B; } break;
		case XK_c: { result = WM_Key_C; } break;
		case XK_d: { result = WM_Key_D; } break;
		case XK_e: { result = WM_Key_E; } break;
		case XK_f: { result = WM_Key_F; } break;
		case XK_g: { result = WM_Key_G; } break;
		case XK_h: { result = WM_Key_H; } break;
		case XK_i: { result = WM_Key_I; } break;
		case XK_j: { result = WM_Key_J; } break;
		case XK_k: { result = WM_Key_K; } break;
		case XK_l: { result = WM_Key_L; } break;
		case XK_m: { result = WM_Key_M; } break;
		case XK_n: { result = WM_Key_N; } break;
		case XK_o: { result = WM_Key_O; } break;
		case XK_p: { result = WM_Key_P; } break;
		case XK_q: { result = WM_Key_Q; } break;
		case XK_r: { result = WM_Key_R; } break;
		case XK_s: { result = WM_Key_S; } break;
		case XK_t: { result = WM_Key_T; } break;
		case XK_u: { result = WM_Key_U; } break;
		case XK_v: { result = WM_Key_V; } break;
		case XK_w: { result = WM_Key_W; } break;
		case XK_x: { result = WM_Key_X; } break;
		case XK_y: { result = WM_Key_Y; } break;
		case XK_z: { result = WM_Key_Z; } break;

		//- Digits
		case XK_0: { result = WM_Key_0; } break;
		case XK_1: { result = WM_Key_1; } break;
		case XK_2: { result = WM_Key_2; } break;
		case XK_3: { result = WM_Key_3; } break;
		case XK_4: { result = WM_Key_4; } break;
		case XK_5: { result = WM_Key_5; } break;
		case XK_6: { result = WM_Key_6; } break;
		case XK_7: { result = WM_Key_7; } break;
		case XK_8: { result = WM_Key_8; } break;
		case XK_9: { result = WM_Key_9; } break;

		//- Function Keys
		case XK_F1:  { result = WM_Key_F1;  } break;
		case XK_F2:  { result = WM_Key_F2;  } break;
		case XK_F3:  { result = WM_Key_F3;  } break;
		case XK_F4:  { result = WM_Key_F4;  } break;
		case XK_F5:  { result = WM_Key_F5;  } break;
		case XK_F6:  { result = WM_Key_F6;  } break;
		case XK_F7:  { result = WM_Key_F7;  } break;
		case XK_F8:  { result = WM_Key_F8;  } break;
		case XK_F9:  { result = WM_Key_F9;  } break;
		case XK_F10: { result = WM_Key_F10; } break;
		case XK_F11: { result = WM_Key_F11; } break;
		case XK_F12: { result = WM_Key_F12; } break;

		//- Navigation & Editing
		case XK_Escape:    { result = WM_Key_Esc;       } break;
		case XK_Tab:       { result = WM_Key_Tab;       } break;
		case XK_Caps_Lock: { result = WM_Key_CapsLock;  } break;
		case XK_space:     { result = WM_Key_Space;     } break;
		case XK_Return:    { result = WM_Key_Enter;     } break;
		case XK_BackSpace: { result = WM_Key_Backspace; } break;
		case XK_Delete:    { result = WM_Key_Delete;    } break;
		case XK_Insert:    { result = WM_Key_Insert;    } break;
		case XK_Home:      { result = WM_Key_Home;      } break;
		case XK_End:       { result = WM_Key_End;       } break;
		case XK_Page_Up:   { result = WM_Key_PageUp;    } break;
		case XK_Page_Down: { result = WM_Key_PageDown;  } break;
		case XK_Left:      { result = WM_Key_Left;      } break;
		case XK_Right:     { result = WM_Key_Right;     } break;
		case XK_Up:        { result = WM_Key_Up;        } break;
		case XK_Down:      { result = WM_Key_Down;      } break;

		//- Modifiers (RightAlt / ISO_Level3_Shift kept distinct for AltGr)
		case XK_Shift_L:          { result = WM_Key_LeftShift;  } break;
		case XK_Shift_R:          { result = WM_Key_RightShift; } break;
		case XK_Control_L:        { result = WM_Key_LeftCtrl;   } break;
		case XK_Control_R:        { result = WM_Key_RightCtrl;  } break;
		case XK_Alt_L:            { result = WM_Key_LeftAlt;    } break;
		case XK_Alt_R:
		case XK_ISO_Level3_Shift: { result = WM_Key_RightAlt;   } break;
		case XK_Super_L:          { result = WM_Key_LeftSuper;  } break;
		case XK_Super_R:          { result = WM_Key_RightSuper; } break;

		//- Punctuation & Symbols
		case XK_grave:        { result = WM_Key_Tick;         } break;
		case XK_minus:        { result = WM_Key_Minus;        } break;
		case XK_equal:        { result = WM_Key_Equal;        } break;
		case XK_bracketleft:  { result = WM_Key_LeftBracket;  } break;
		case XK_bracketright: { result = WM_Key_RightBracket; } break;
		case XK_backslash:    { result = WM_Key_Backslash;    } break;
		case XK_semicolon:    { result = WM_Key_Semicolon;    } break;
		case XK_apostrophe:   { result = WM_Key_Quote;        } break;
		case XK_comma:        { result = WM_Key_Comma;        } break;
		case XK_period:       { result = WM_Key_Period;       } break;
		case XK_slash:        { result = WM_Key_Slash;        } break;

		//- Numpad
		case XK_KP_0:        case XK_KP_Insert:    { result = WM_Key_0;      } break;
		case XK_KP_1:        case XK_KP_End:       { result = WM_Key_1;      } break;
		case XK_KP_2:        case XK_KP_Down:      { result = WM_Key_2;      } break;
		case XK_KP_3:        case XK_KP_Page_Down: { result = WM_Key_3;      } break;
		case XK_KP_4:        case XK_KP_Left:      { result = WM_Key_4;      } break;
		case XK_KP_5:        case XK_KP_Begin:     { result = WM_Key_5;      } break;
		case XK_KP_6:        case XK_KP_Right:     { result = WM_Key_6;      } break;
		case XK_KP_7:        case XK_KP_Home:      { result = WM_Key_7;      } break;
		case XK_KP_8:        case XK_KP_Up:        { result = WM_Key_8;      } break;
		case XK_KP_9:        case XK_KP_Page_Up:   { result = WM_Key_9;      } break;
		case XK_KP_Enter:                          { result = WM_Key_Enter;  } break;
		case XK_KP_Add:                            { result = WM_Key_Equal;  } break;
		case XK_KP_Subtract:                       { result = WM_Key_Minus;  } break;
		case XK_KP_Divide:                         { result = WM_Key_Slash;  } break;
		case XK_KP_Decimal:  case XK_KP_Delete:    { result = WM_Key_Period; } break;
	}
	return result;
}

internal void	lnx_wm_rebuild_keycode_map(Display *dpy)
{
	MemoryZeroArray(lnx_x11_keycode_to_wm_key);

	int min_kc = 0, max_kc = 0;
	XDisplayKeycodes(dpy, &min_kc, &max_kc);
	Assert(min_kc >= 0 && max_kc <= 255 && min_kc <= max_kc);

	int keysyms_per_kc = 0;
	KeySym *syms = XGetKeyboardMapping(dpy, (KeyCode)min_kc, max_kc - min_kc + 1, &keysyms_per_kc);
	Assert(syms != 0 && keysyms_per_kc > 0);

	for(int kc = min_kc; kc <= max_kc; kc += 1)
	{
		KeySym base_ks = syms[(kc - min_kc) * keysyms_per_kc + 0];
		lnx_x11_keycode_to_wm_key[kc] = lnx_wm_key_from_base_keysym(base_ks);
	}

	XFree(syms);
}

internal WM_Modifiers	lnx_wm_recompute_modifiers(void)
{
	WM_Modifiers mods = 0;
	if(wm_key_is_down(WM_Key_LeftShift) || wm_key_is_down(WM_Key_RightShift)) { mods |= WM_Modifier_Shift; }
	if(wm_key_is_down(WM_Key_LeftCtrl)  || wm_key_is_down(WM_Key_RightCtrl))  { mods |= WM_Modifier_Ctrl;  }
	if(wm_key_is_down(WM_Key_LeftAlt))                                            { mods |= WM_Modifier_Alt;   }
	return mods;
}

internal int lnx_moveresize_code_from_pos(LNX_WM_Window *window, Vec2F32 pos, bool *in_client_area_out)
{
	Assert(window != 0);
	Assert(in_client_area_out != 0);

	*in_client_area_out = 1;
	int result = 0;

	if(window->custom_border)
	{
		f32 w        = window->last_synced_rect.x1 - window->last_synced_rect.x0;
		f32 h        = window->last_synced_rect.y1 - window->last_synced_rect.y0;
		f32 border   = 6.f;
		f32 titlebar = 30.f;

		bool on_left   = (pos.x >= 0.f && pos.x < border);
		bool on_right  = (pos.x >= w - border && pos.x < w);
		bool on_top    = (pos.y >= 0.f && pos.y < border);
		bool on_bottom = (pos.y >= h - border && pos.y < h);

		if(!window->is_maximized)
		{
			if(on_top && on_left)          { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_TOPLEFT;     }
			else if(on_top && on_right)    { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_TOPRIGHT;    }
			else if(on_bottom && on_left)  { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_BOTTOMLEFT;  }
			else if(on_bottom && on_right) { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_BOTTOMRIGHT; }
			else if(on_top)                { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_TOP;         }
			else if(on_bottom)             { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_BOTTOM;      }
			else if(on_left)               { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_LEFT;        }
			else if(on_right)              { *in_client_area_out = 0; result = _NET_WM_MOVERESIZE_SIZE_RIGHT;       }
		}

		if(*in_client_area_out && pos.y >= 0.f && pos.y < titlebar)
		{
			*in_client_area_out = 0;
			result = _NET_WM_MOVERESIZE_MOVE;
		}
	}

	return result;
}

internal Cursor lnx_x11_cursor_from_wm_cursor(WM_Cursor cursor)
{
	Cursor result = lnx_wm_state->cursors[WM_Cursor_Pointer];
	if(cursor < WM_Cursor_COUNT)
	{
		result = lnx_wm_state->cursors[cursor];
	}
	return result;
}

internal void lnx_wm_destroy_pointer_barriers(Display *dpy, LNX_WM_Window *window)
{
	for(int i = 0; i < 4; i += 1)
	{
		if(window->barriers[i] != 0)
		{
			XFixesDestroyPointerBarrier(dpy, window->barriers[i]);
			window->barriers[i] = 0;
		}
	}
}

internal void lnx_wm_acquire_relative_mouse(Display *dpy, LNX_WM_Window *window)
{
	Assert(dpy != 0 && window != 0);
	lnx_wm_destroy_pointer_barriers(dpy, window);
	Window child_return = None;
	int root_x = 0, root_y = 0;
	XTranslateCoordinates(dpy, window->window, DefaultRootWindow(dpy), 0, 0, &root_x, &root_y, &child_return);
	int w = (int)(window->last_synced_rect.x1 - window->last_synced_rect.x0);
	int h = (int)(window->last_synced_rect.y1 - window->last_synced_rect.y0);
	// Reset cursor pos and put barriers up
	if(w > 0 && h > 0)
	{
		int x0 = root_x;
		int y0 = root_y;
		int x1 = root_x + w;
		int y1 = root_y + h;
		XWarpPointer(dpy, None, window->window, 0, 0, 0, 0, w / 2, h / 2);
		window->barriers[0] = XFixesCreatePointerBarrier(dpy, DefaultRootWindow(dpy), x0, y0, x1, y0, BarrierPositiveY, 0, 0);
		window->barriers[1] = XFixesCreatePointerBarrier(dpy, DefaultRootWindow(dpy), x0, y1, x1, y1, BarrierNegativeY, 0, 0);
		window->barriers[2] = XFixesCreatePointerBarrier(dpy, DefaultRootWindow(dpy), x0, y0, x0, y1, BarrierPositiveX, 0, 0);
		window->barriers[3] = XFixesCreatePointerBarrier(dpy, DefaultRootWindow(dpy), x1, y0, x1, y1, BarrierNegativeX, 0, 0);
	}
	// Hide cursor on window
	XDefineCursor(dpy, window->window, lnx_wm_state->cursors[WM_Cursor_Hidden]);
	// Grab & confine pointer
	XGrabPointer(
		dpy,
		window->window,
		True,
		ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
		GrabModeAsync,
		GrabModeAsync,
		window->window,
		lnx_wm_state->cursors[WM_Cursor_Hidden],
		CurrentTime
	);
}

internal void lnx_wm_release_relative_mouse(Display *dpy, LNX_WM_Window *window)
{
	Assert(dpy != 0 && window != 0);
	lnx_wm_destroy_pointer_barriers(dpy, window);
	XUngrabPointer(dpy, CurrentTime);
	XDefineCursor(dpy, window->window, lnx_x11_cursor_from_wm_cursor(window->last_cursor));
}

void	wm_window_set_relative_mouse(WM_Window handle, bool enabled)
{
	LNX_WM_Window *window = (LNX_WM_Window *)handle.u64[0];
	if(window == 0) { return; }

	bool want_enabled = (enabled != 0);
	if(window->relative_mouse_enabled == want_enabled) { return; }
	Display *dpy = lnx_wm_state->display;
	window->relative_mouse_enabled = want_enabled;
	if(want_enabled)
	{
		if(lnx_wm_state->focused_window == window)
		{
			lnx_wm_acquire_relative_mouse(dpy, window);
		}
	}
	else
	{
		lnx_wm_release_relative_mouse(dpy, window);
		// Recenter cursor on exit so UI doesn't jump to a stale corner
		f32 w = window->last_synced_rect.x1 - window->last_synced_rect.x0;
		f32 h = window->last_synced_rect.y1 - window->last_synced_rect.y0;
		if(w > 0.f && h > 0.f)
		{
			XWarpPointer(dpy, None, window->window, 0, 0, 0, 0, (int)(w * 0.5f), (int)(h * 0.5f));
		}
	}
}

internal void lnx_wm_ack_resize_sync(LNX_WM_Window *window)
{
	if(window != 0 && window->waiting_for_resize)
	{
		window->waiting_for_resize = 0;
		XSyncValue sync_value;
		XSyncIntsToValue(
			&sync_value,
			(unsigned int)(window->counter_value & 0xffffffffu),
			(int)(window->counter_value >> 32)
		);
		XSyncSetCounter(lnx_wm_state->display, window->counter_xid, sync_value);
	}
}

internal void lnx_wm_sync_window_state_atoms(LNX_WM_Window *w)
{
	Display *dpy = lnx_wm_state->display;
	Atom actual_type = 0;
	int actual_format = 0;
	unsigned long count = 0, bytes_after = 0;
	Atom *props = 0;

	if(XGetWindowProperty(dpy, w->window, lnx_wm_state->net_wm_state_atom, 0, 64, False, XA_ATOM,
		       &actual_type, &actual_format, &count, &bytes_after, (unsigned char **)&props) == Success && props != 0)
	{
		bool fs = 0, max_h = 0, max_v = 0;
		for(unsigned long i = 0; i < count; i += 1)
		{
			if(props[i] == lnx_wm_state->net_wm_state_fullscreen_atom)     { fs    = 1; }
			if(props[i] == lnx_wm_state->net_wm_state_maximized_horz_atom) { max_h = 1; }
			if(props[i] == lnx_wm_state->net_wm_state_maximized_vert_atom) { max_v = 1; }
		}
		w->is_fullscreen = fs;
		w->is_maximized  = (max_h && max_v);
		XFree(props);
	}
}

WM_EventList	wm_get_events(Arena *arena, bool wait)
{
	WM_EventList evts = {0};
	Display *dpy = lnx_wm_state->display;


	lnx_wm_ack_resize_sync(lnx_wm_state->focused_window);
	for(;;)
	{
		if(XPending(dpy) == 0)
		{
			struct pollfd poll_fds[2] =
				{
					{ .fd = ConnectionNumber(dpy),       .events = POLLIN },
					{ .fd = lnx_wm_state->wakeup_fd,     .events = POLLIN },
				};
			int timeout = (wait && evts.count == 0) ? -1 : 0;
			poll(poll_fds, ArrayCount(poll_fds), timeout);

			if(poll_fds[1].revents & POLLIN)
			{
				u64 dummy = 0;
				LNX_RETRY_ON_EINTR(read(lnx_wm_state->wakeup_fd, &dummy, sizeof(dummy)));
				wait = 0;
			}
		}

		while(XPending(dpy) > 0)
		{
			XEvent evt = {0};
			XNextEvent(dpy, &evt);

			//- 1. XInput2 Raw Mouse Motion (Gameplay locked-cursor look)
			if(evt.type == GenericEvent && evt.xcookie.extension == lnx_wm_state->xi_opcode)
			{
				bool	got_data = XGetEventData(dpy, &evt.xcookie);
				Assert(got_data);
				LNX_WM_Window *fw = lnx_wm_state->focused_window;
				if(evt.xcookie.evtype == XI_RawMotion && fw != 0 && fw->relative_mouse_enabled)
				{
					XIRawEvent *raw = (XIRawEvent *)evt.xcookie.data;
					double *val = raw->raw_values;
					Vec2F32 delta = {0};
					if(XIMaskIsSet(raw->valuators.mask, 0)) { delta.x = (f32)(*val++); }
					if(XIMaskIsSet(raw->valuators.mask, 1)) { delta.y = (f32)(*val++); }

					WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_MouseMove);
					e->window.u64[0] = (u64)fw;
					e->modifiers     = lnx_wm_state->modifier_state;
					e->delta         = delta;
				}
				XFreeEventData(dpy, &evt.xcookie);
				continue;
			}

			//- 2. Active IME filtering (only when text input is enabled on target window)
			LNX_WM_Window *window = lnx_window_from_x11window(evt.xany.window);
			if(window != 0 && window->text_input_enabled && XFilterEvent(&evt, window->window))
			{
				continue;
			}

			switch(evt.type)
			{
				default: break;

				//- Clipboard: external app pasting from us
				case SelectionRequest:
					{
						XSelectionRequestEvent *req = &evt.xselectionrequest;
						Atom dst_property = (req->property == None) ? req->target : req->property;

						if(req->target == lnx_wm_state->targets)
						{
							Atom formats[] = { lnx_wm_state->utf8_string, XA_STRING };
							XChangeProperty(req->display, req->requestor, dst_property, XA_ATOM, 32, PropModeReplace, (u8 *)formats, ArrayCount(formats));
						}
						else if(req->target == lnx_wm_state->utf8_string || req->target == XA_STRING)
						{
							XChangeProperty(req->display, req->requestor, dst_property, req->target, 8, PropModeReplace, lnx_wm_state->clipboard_text.str, (int)lnx_wm_state->clipboard_text.size);
						}

						XEvent response = {0};
						response.type                 = SelectionNotify;
						response.xselection.display   = req->display;
						response.xselection.requestor = req->requestor;
						response.xselection.selection = req->selection;
						response.xselection.target    = req->target;
						response.xselection.time      = req->time;
						response.xselection.property  = dst_property;
						XSendEvent(req->display, req->requestor, False, 0, &response);
					} break;

				//- Physical Scancode Key Presses/Releases + Text Input
				case MappingNotify:
					{
						XRefreshKeyboardMapping(&evt.xmapping);
						if(evt.xmapping.request == MappingKeyboard)
						{
							lnx_wm_rebuild_keycode_map(dpy);
						}
					}break;

				case KeyPress:
				case KeyRelease:
					{
						if(window == 0) { break; }
						bool is_press = (evt.type == KeyPress);
						if(is_press) { lnx_wm_state->last_event_time = evt.xkey.time; }

						WM_Key key = lnx_x11_keycode_to_wm_key[(u8)evt.xkey.keycode];
						bool is_repeat = 0;

						if(key != WM_Key_Null)
						{
							u64 mask = (1ull << (key & 63));
							is_repeat = is_press && ((lnx_wm_state->key_down_state[key >> 6] & mask) != 0);
							if(is_press) { lnx_wm_state->key_down_state[key >> 6] |=  mask; }
							else         { lnx_wm_state->key_down_state[key >> 6] &= ~mask; }
							lnx_wm_state->modifier_state = lnx_wm_recompute_modifiers();
							WM_Event *e = wm_event_list_push_new(arena, &evts, is_press ? WM_EventKind_Press : WM_EventKind_Release);
							e->window.u64[0] = (u64)window;
							e->modifiers     = lnx_wm_state->modifier_state;
							e->key           = key;
							e->is_repeat     = is_repeat;
						}

						// Decode UTF-8 text only on KeyPress when text input is active and Ctrl/LeftAlt aren't held
						if(window->text_input_enabled && is_press && !(lnx_wm_state->modifier_state & (WM_Modifier_Ctrl | WM_Modifier_Alt)))
						{
							Assert(window->xic != 0);
							u8 text[256] = {0};
							Status status = 0;
							int text_size = Xutf8LookupString(window->xic, &evt.xkey, (char *)text, sizeof(text), 0, &status);
							Assert(status != XBufferOverflow);

							for(u64 off = 0; off < (u64)text_size;)
							{
								UnicodeDecode decode = utf8_decode(text + off, (u64)text_size - off);
								if(decode.codepoint >= 32 && decode.codepoint != 127)
								{
									WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_Text);
									e->window.u64[0] = (u64)window;
									e->modifiers     = lnx_wm_state->modifier_state;
									e->character     = decode.codepoint;
								}
								if(decode.inc == 0) { break; }
								off += decode.inc;
							}
						}
					}break;

				//- Mouse Buttons, Scroll & Custom Border Resize/Move
				case ButtonPress:
				case ButtonRelease:
					{
						if(window == 0) { break; }
						bool is_press = (evt.type == ButtonPress);
						if(is_press) { lnx_wm_state->last_event_time = evt.xbutton.time; }

						Vec2F32 pos = vec_2f32((f32)evt.xbutton.x, (f32)evt.xbutton.y);
						window->last_mouse_pos = pos;

						bool in_client_area = 1;
						int moveresize_code = 0;
						if(window->custom_border && !window->relative_mouse_enabled)
						{
							moveresize_code = lnx_moveresize_code_from_pos(window, pos, &in_client_area);
						}

						if(!in_client_area && is_press && evt.xbutton.button == Button1)
						{
							XEvent xev = {0};
							xev.xclient.type         = ClientMessage;
							xev.xclient.display      = dpy;
							xev.xclient.window       = window->window;
							xev.xclient.message_type = lnx_wm_state->net_wm_moveresize_atom;
							xev.xclient.format       = 32;
							xev.xclient.data.l[0]    = evt.xbutton.x_root;
							xev.xclient.data.l[1]    = evt.xbutton.y_root;
							xev.xclient.data.l[2]    = moveresize_code;
							xev.xclient.data.l[3]    = Button1; // ICCCM / EWMH source button
							xev.xclient.data.l[4]    = 1;       // source indication: 1 = normal application
							XSendEvent(dpy, DefaultRootWindow(dpy), False, SubstructureRedirectMask | SubstructureNotifyMask, &xev);
						}
						else
						{
							WM_Modifiers modifiers = lnx_wm_state->modifier_state;
							unsigned int btn = evt.xbutton.button;

							if(btn >= Button1 && btn <= Button3)
							{
								WM_Key key = (WM_Key)(WM_Key_LeftMouseButton + (btn - Button1));
								u64 mask = (1ull << (key & 63));
								if(is_press) { lnx_wm_state->key_down_state[key >> 6] |=  mask; }
								else         { lnx_wm_state->key_down_state[key >> 6] &= ~mask; }

								WM_Event *e = wm_event_list_push_new(arena, &evts, is_press ? WM_EventKind_Press : WM_EventKind_Release);
								e->window.u64[0] = (u64)window;
								e->modifiers     = modifiers;
								e->key           = key;
								e->pos           = pos;
							}
							else if(is_press && (btn >= Button4 && btn <= 7))
							{
								WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_Scroll);
								e->window.u64[0] = (u64)window;
								e->modifiers     = modifiers;
								e->pos           = pos;
								e->delta         = v2f32(btn == 6 ? -120.f : btn == 7 ? +120.f : 0.f,
				 btn == Button4 ? -120.f : btn == Button5 ? +120.f : 0.f);
							}
						}
					}break;

				//- Mouse Motion & Custom Border Cursor Updates
				case MotionNotify:
					{
						if(window == 0 || window->relative_mouse_enabled) { break; }

						Vec2F32 pos = v2f32((f32)evt.xmotion.x, (f32)evt.xmotion.y);
						window->last_mouse_pos = pos;

						WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_MouseMove);
						e->window.u64[0] = (u64)window;
						e->modifiers     = lnx_wm_state->modifier_state;
						e->pos           = pos;

						if(window->custom_border)
						{
							bool in_client_area = 1;
							int code = lnx_moveresize_code_from_pos(window, pos, &in_client_area);
							WM_Cursor cursor = WM_Cursor_Pointer;
							if(!in_client_area)
							{
								switch(code)
								{
									case _NET_WM_MOVERESIZE_SIZE_TOPLEFT:
									case _NET_WM_MOVERESIZE_SIZE_BOTTOMRIGHT: { cursor = WM_Cursor_DownRight; } break;
									case _NET_WM_MOVERESIZE_SIZE_TOPRIGHT:
									case _NET_WM_MOVERESIZE_SIZE_BOTTOMLEFT:  { cursor = WM_Cursor_UpRight; } break;
									case _NET_WM_MOVERESIZE_SIZE_LEFT:
									case _NET_WM_MOVERESIZE_SIZE_RIGHT:       { cursor = WM_Cursor_LeftRight; } break;
									case _NET_WM_MOVERESIZE_SIZE_TOP:
									case _NET_WM_MOVERESIZE_SIZE_BOTTOM:      { cursor = WM_Cursor_UpDown; } break;
									default: break;
								}
							}
							if(window->last_cursor != cursor)
							{
								window->last_cursor = cursor;
								XDefineCursor(dpy, window->window, lnx_wm_state->cursors[cursor]);
							}
						}
					} break;

				//- Window Lifecycle, Focus & Keymap Resync
				case MapNotify:
					{
						if(window != 0)
						{
							window->is_mapped = 1;
							if(window->pending_focus)
							{
								window->pending_focus = 0;
								lnx_wm_apply_focus(window);
							}
						}
					} break;

				case UnmapNotify:
					{
						if(window != 0) { window->is_mapped = 0; }
					} break;

				case FocusIn:
					{
						if(window == 0) { break; }
						if(evt.xfocus.mode == NotifyGrab || evt.xfocus.mode == NotifyUngrab) { break; }
						if(window->relative_mouse_enabled)
						{
							lnx_wm_acquire_relative_mouse(dpy, window);
						}
						WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_WindowGainFocus);
						e->window.u64[0] = (u64)window;
						lnx_wm_state->focused_window = window;
					}break;

				case FocusOut:
					{
						if(window == 0) { break; }
						if(evt.xfocus.mode == NotifyGrab || evt.xfocus.mode == NotifyUngrab) { break; }
						MemoryZeroArray(lnx_wm_state->key_down_state);
						lnx_wm_state->modifier_state = 0;
						// Release grab/barriers while unfocused, but keep window->relative_mouse_enabled = 1
						// so FocusIn automatically re-locks when switching back
						if(window->relative_mouse_enabled)
						{
							lnx_wm_release_relative_mouse(dpy, window);
						}
						WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_WindowLoseFocus);
						e->window.u64[0] = (u64)window;
						if (lnx_wm_state->focused_window == window) {
							lnx_wm_state->focused_window = 0;
						}
					}break;

				case ConfigureNotify:
					{
						if(window != 0)
						{
							Rng2F32 rect = r2f32p((f32)evt.xconfigure.x, (f32)evt.xconfigure.y,
			     (f32)(evt.xconfigure.x + evt.xconfigure.width),
			     (f32)(evt.xconfigure.y + evt.xconfigure.height));
							Vec2F32 old_dim = dim_2f32(window->last_synced_rect);
							Vec2F32 new_dim = dim_2f32(rect);
							window->last_synced_rect = rect;

							if(new_dim.x != old_dim.x || new_dim.y != old_dim.y)
							{
								WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_WindowResize);
								e->window.u64[0] = (u64)window;
								e->pos           = new_dim;
							}
						}
					} break;

				case ClientMessage:
					{
						if(window != 0)
						{
							Atom protocol = (Atom)evt.xclient.data.l[0];
							if(protocol == lnx_wm_state->wm_delete_window_atom)
							{
								WM_Event *e = wm_event_list_push_new(arena, &evts, WM_EventKind_WindowClose);
								e->window.u64[0] = (u64)window;
							}
							else if(protocol == lnx_wm_state->wm_sync_request_atom)
							{
								u32 counter_low = (u32)evt.xclient.data.l[2];
								u32 counter_hi  = (u32)evt.xclient.data.l[3];
								window->counter_value = (counter_low | ((u64)counter_hi << 32));
								window->waiting_for_resize = 1;
							}
						}
					} break;

				case PropertyNotify:
					{
						if(window != 0)
						{
							if(evt.xproperty.atom == lnx_wm_state->net_wm_state_atom)
							{
								lnx_wm_sync_window_state_atoms(window);
							}
							else if(evt.xproperty.atom == lnx_wm_state->wm_state_atom)
							{
								Atom actual_type = 0;
								int actual_format = 0;
								unsigned long count = 0, bytes_after = 0;
								unsigned long *data = 0;
								if(XGetWindowProperty(dpy, window->window, lnx_wm_state->wm_state_atom, 0, 2, False, AnyPropertyType,
			      &actual_type, &actual_format, &count, &bytes_after, (unsigned char **)&data) == Success && data != 0)
								{
									window->is_minimized = (data[0] == IconicState);
									XFree(data);
								}
							}
						}
					} break;
			}
		}

		if((evts.count > 0 || wait == 0))
		{
			break;
		}
	}

	XFlush(dpy);
	return evts;
}

Vec2F32 wm_mouse_from_window(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return v2f32(0, 0); }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	return w->last_mouse_pos;
}

Rng2F32	wm_client_rect_from_window(WM_Window handle)
{
	if(wm_window_match(handle, wm_window_zero())) { return r2f32p(0, 0, 0, 0); }
	LNX_WM_Window *w = (LNX_WM_Window *)handle.u64[0];
	Vec2F32 dim = dim_2f32(w->last_synced_rect);
	return r2f32p(0.f, 0.f, dim.x, dim.y);
}
