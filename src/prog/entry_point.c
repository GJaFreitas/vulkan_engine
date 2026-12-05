#include "base_core.h"
#include "base_math.h"
#include "base_str.h"
#include "vk_core.h"
#include "render_core.h"
#include "window_manager.h"
#include <stdio.h>

void	thread_entry(void *ptr);

typedef struct
{
	Barrier		sim_barrier;
	LaneCtx		lctx;
	R_FrameRing	*ring;
} ThreadParams;

typedef struct App_Window App_Window;
struct App_Window
{
	App_Window *next;
	App_Window *prev;
	WM_Window   handle;
	R_Handle    equip;
};

internal App_Window *
app_window_open(Arena *arena, App_Window **first, App_Window **last, Rng2F32 rect, String8 title)
{
	App_Window *win = push_array(arena, App_Window, 1);
	win->handle = wm_window_open(rect, 0, title);
	win->equip  = r_window_equip(win->handle);
	DLLPushBack(*first, *last, win);
	return win;
}

internal void
app_window_close(App_Window **first, App_Window **last, App_Window *win)
{
	if(win != 0)
	{
		r_window_unequip(win->handle, win->equip);
		wm_window_close(win->handle);
		DLLRemove(*first, *last, win);
	}
}

internal App_Window *
app_window_from_handle(App_Window *first, WM_Window handle)
{
	for(App_Window *w = first; w != 0; w = w->next)
	{
		if(w->handle.u64[0] == handle.u64[0])
		{
			return w;
		}
	}
	return 0;
}

internal void
app_publish_window_snapshots(R_FrameRing *ring, App_Window *first)
{
	R_WindowSnapshot snapshots[R_MAX_WINDOWS] = {0};
	u32 count = 0;
	for(App_Window *w = first; w != 0 && count < R_MAX_WINDOWS; w = w->next)
	{
		Rng2F32 rect = wm_client_rect_from_window(w->handle);
		snapshots[count].window        = w->handle;
		snapshots[count].client_size.x = (u32)Max(0.0f, rect.x1 - rect.x0);
		snapshots[count].client_size.y = (u32)Max(0.0f, rect.y1 - rect.y0);
		count += 1;
	}
	r_frame_ring_set_active_windows(ring, snapshots, count);
}

void	entry_point(int argc, char **argv)
{
	Temp	scratch = scratch_begin(0, 0);
	// TODO: Change this, 2 is for debug purposes
	u32	thread_count = 2;
	ThreadParams	*params = push_array(scratch.arena, ThreadParams, thread_count);
	Thread		*threads = push_array(scratch.arena, Thread, thread_count);
	Barrier	barriers = barrier_alloc(thread_count);
	Barrier sim_barrier = barrier_alloc(thread_count - 1);
	u64	broadcast_val = 0;

	// Mutex and condvar initialization
	R_FrameRing	*ring = push_array(scratch.arena, R_FrameRing, 1);
	r_frame_ring_init(ring);

	// Thread start
	for (u32 i = 0; i < thread_count; i++) {
		params[i].lctx.lane_idx = i;
		params[i].lctx.lane_count = thread_count;
		params[i].lctx.barrier = barriers;
		params[i].lctx.broadcast_memory = &broadcast_val;
		params[i].ring = ring;
		params[i].sim_barrier = sim_barrier;
		threads[i] = thread_launch(thread_entry, &params[i]);
	}
	for (u32 i = 0; i < thread_count; i++) {
		thread_join(threads[i]);
	}
	r_frame_ring_release(ring);
	scratch_end(scratch);
}

void thread_entry(void *ptr)
{
	ThreadParams params = *(ThreadParams *)ptr;
	lane_ctx(params.lctx);
	R_FrameRing *ring = params.ring;

	// 1. Setup: Lane 0 initializes OS Windowing + Vulkan and opens initial window(s)
	Arena      *app_arena = 0;
	App_Window *first_win = 0;
	App_Window *last_win  = 0;

	if(params.lctx.lane_idx == 0)
	{
		app_arena = arena_alloc();
		wm_init();
		r_init();
		app_window_open(app_arena, &first_win, &last_win, r2f32p(0, 0, 800, 600), str8_lit_const("yippe"));
		app_publish_window_snapshots(ring, first_win);
	}

	// Wait until Lane 0 has published the initial window list before Sim starts producing
	lane_sync();

	// Worker lanes (1..N-1) bind the sub-context so lane_sync() works across workers only
	LaneCtx sim_lctx = params.lctx;
	if(params.lctx.lane_idx > 0)
	{
		sim_lctx.lane_idx   = params.lctx.lane_idx - 1;
		sim_lctx.lane_count = params.lctx.lane_count - 1;
		sim_lctx.barrier    = params.sim_barrier;
		lane_ctx(sim_lctx);
	}

	Temp scratch = scratch_begin(0, 0);

	// 2. Unified Multi-Window Frame Loop
	for(;;)
	{
		arena_clear(scratch.arena);

		// --- RENDER / OS LANE (Global Lane 0) ---
		if(params.lctx.lane_idx == 0)
		{
			WM_EventList events = wm_get_events(scratch.arena, false);
			for(WM_Event *ev = events.first; ev != 0; ev = ev->next)
			{
				if(ev->kind == WM_EventKind_WindowClose)
				{
					App_Window *target = app_window_from_handle(first_win, ev->window);
					app_window_close(&first_win, &last_win, target);
				}
			}

			app_publish_window_snapshots(ring, first_win);

			if(first_win == 0)
			{
				r_frame_ring_signal_quit(ring);
				break;
			}

			R_FramePacket *pkt = r_frame_ring_begin_consume(ring);
			if(pkt == 0)
			{
				break;
			}

			r_begin_frame();
			for(R_WindowPassNode *wp = pkt->window_passes.first; wp != 0; wp = wp->next)
			{
				// Guard against a window closed between Sim produce and Render consume
				App_Window *win = app_window_from_handle(first_win, wp->window);
				if(win == 0)
				{
					continue;
				}

				r_window_begin_frame(win->handle, win->equip);
				r_window_submit(win->handle, win->equip, &wp->passes);
				r_window_end_frame(win->handle, win->equip);
			}
			r_end_frame();

			r_frame_ring_end_consume(ring);
		}
		// --- SIM / UI WORKER LANES (Global Lanes 1..N-1) ---
		else
		{
			R_FramePacket   *pkt = 0;
			R_WindowSnapshot windows[R_MAX_WINDOWS] = {0};
			u32              window_count = 0;

			if(lane_idx() == 0)
			{
				pkt          = r_frame_ring_begin_produce(ring);
				window_count = r_frame_ring_get_active_windows(ring, windows);
			}
			lane_sync_u64((u64 *)&pkt, 0);

			if(pkt == 0)
			{
				break;
			}

			if(lane_idx() == 0)
			{
				for(u32 i = 0; i < window_count; i += 1)
				{
					R_WindowPassNode *wp = r_frame_packet_push_window(pkt, windows[i].window);
					// TODO(ui): Build UI for windows[i] (using windows[i].client_size) into pkt->arena & wp->passes
					(void)wp;
				}
			}

			// TODO(sim/ui): Parallel-for jobs across worker lanes here (synced with lane_sync())

			lane_sync();
			if(lane_idx() == 0)
			{
				r_frame_ring_end_produce(ring);
			}
		}
	}

	scratch_end(scratch);

	// 3. Shutdown: Restore global LaneCtx, sync all lanes, clean up any remaining windows
	lane_ctx(params.lctx);
	lane_sync();
	if(lane_idx() == 0)
	{
		while(first_win != 0)
		{
			app_window_close(&first_win, &last_win, first_win);
		}
		// r_shutdown();
		arena_release(app_arena);
	}
}
