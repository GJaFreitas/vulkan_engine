#include "base_core.h"
#include "ui_theme.h"
#include "base_math.h"
#include "base_str.h"
#include "vk_core.h"
#include "render_core.h"
#include "window_manager.h"
#include "ui_core.h"
#include "base_file.h"
#include "dl_core.h"
#include <stdio.h>
#include <unistd.h>

void	thread_entry(void *ptr);

typedef struct
{
	Barrier		sim_barrier;
	LaneCtx		lctx;
	R_FrameRing	*ring;
} ThreadParams;

typedef struct RenderLoopCtx
{
	R_FrameRing *ring;
	WM_Window    windows[R_MAX_WINDOWS];
	R_Handle     equips[R_MAX_WINDOWS];
	u32          window_count;
} RenderLoopCtx;

typedef struct SimLoopCtx
{
	R_FrameRing *ring;
	UI_State    *ui_states[R_MAX_WINDOWS];
	WM_Window    ui_windows[R_MAX_WINDOWS];
	u32          ui_count;
	u64          prev_us;
} SimLoopCtx;


// TODO: This stuff needs to live somewhere else maybe even codegen or something
const static String8 dynamic_ui_file_name = str8_lit_const("src/ui/ui_dynamic.c");
const static String8 editor_theme_file_name = str8_lit_const("data/themes/editor_theme.toml");
static void          (*ui_func)(void) = 0;

void	entry_point(int argc, char **argv)
{
	Temp	scratch = scratch_begin(0, 0);

	// Init stuff
	file_start_watch(dynamic_ui_file_name);
	file_start_watch(editor_theme_file_name);
	DL_FileHandle ui_module = {0};
	if (dl_recompile(str8_lit_const("meson compile -C build")))
	{
		ui_module = dl_load_file(str8_lit_const("/home/bag/dev/window/build/libgame_module.so"));
		ui_func   = dl_load_function(ui_module, str8_lit("draw_editor_ui"));
	}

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

internal void
render_loop(RenderLoopCtx *ctx)
{
	Temp scratch = scratch_begin(0, 0);

	for(;;)
	{
		arena_clear(scratch.arena);

		WM_EventList events = wm_get_events(scratch.arena, false);
		for(WM_Event *ev = events.first; ev != 0; ev = ev->next)
		{
		}

		R_WindowSnapshot snaps[R_MAX_WINDOWS] = {0};
		for(u32 i = 0; i < ctx->window_count; i += 1)
		{
			Rng2F32 rect = wm_client_rect_from_window(ctx->windows[i]);
			snaps[i].window        = ctx->windows[i];
			snaps[i].client_size.x = (u32)Max(0.0f, rect.x1 - rect.x0);
			snaps[i].client_size.y = (u32)Max(0.0f, rect.y1 - rect.y0);
			snaps[i].mouse         = wm_mouse_from_window(ctx->windows[i]);
		}
		r_frame_ring_publish_inputs(ctx->ring, snaps, ctx->window_count, events);

		if(ctx->window_count == 0)
		{
			r_frame_ring_signal_quit(ctx->ring);
			break;
		}

		R_FramePacket *pkt = r_frame_ring_begin_consume(ctx->ring);
		if(pkt == 0)
		{
			break;
		}

		r_begin_frame();
		for(R_WindowPassNode *wp = pkt->window_passes.first; wp != 0; wp = wp->next)
		{
			for(u32 i = 0; i < ctx->window_count; i += 1)
			{
				if(ctx->windows[i].u64[0] == wp->window.u64[0])
				{
					r_window_begin_frame(ctx->windows[i], ctx->equips[i]);
					r_window_submit(ctx->windows[i], ctx->equips[i], &wp->passes);
					r_window_end_frame(ctx->windows[i], ctx->equips[i]);
					break;
				}
			}
		}
		r_end_frame();

		r_frame_ring_end_consume(ctx->ring);
	}

	scratch_end(scratch);
}

internal void
sim_loop(SimLoopCtx *ctx)
{
	for(;;)
	{
		R_FramePacket   *pkt = 0;
		R_WindowSnapshot snaps[R_MAX_WINDOWS] = {0};
		WM_EventList     wm_events = {0};
		u32              snap_count = 0;

		if(lane_idx() == 0)
		{
			pkt        = r_frame_ring_begin_produce(ctx->ring);
			snap_count = r_frame_ring_consume_inputs(ctx->ring, snaps, &wm_events);
		}
		lane_sync_u64((u64 *)&pkt, 0);

		if(pkt == 0)
		{
			break;
		}

		// Parallel jobs across worker lanes here

		if(lane_idx() == 0)
		{
			u64 now_us   = get_ms();
			f32 dt       = Clamp(0.0001f, (f32)(now_us - ctx->prev_us) / 1000000.0f, 0.1f);
			ctx->prev_us = now_us;

			if (dt < 16.6) {
				usleep((16.6 - dt) * 1000);
			}

			// Release UI_State for any closed windows
			for(u32 i = 0; i < ctx->ui_count; )
			{
				bool alive = 0;
				for(u32 s = 0; s < snap_count; s += 1)
				{
					if(snaps[s].window.u64[0] == ctx->ui_windows[i].u64[0]) { alive = 1; break; }
				}
				if(!alive)
				{
					ui_state_release(ctx->ui_states[i]);
					ctx->ui_count -= 1;
					ctx->ui_windows[i] = ctx->ui_windows[ctx->ui_count];
					ctx->ui_states[i]  = ctx->ui_states[ctx->ui_count];
				}
				else
				{
					i += 1;
				}
			}

			// Build UI & emit passes per active window
			for(u32 s = 0; s < snap_count; s += 1)
			{
				if(snaps[s].client_size.x == 0 || snaps[s].client_size.y == 0) { continue; }

				UI_State *ui = 0;
				for(u32 i = 0; i < ctx->ui_count; i += 1)
				{
					if(ctx->ui_windows[i].u64[0] == snaps[s].window.u64[0]) { ui = ctx->ui_states[i]; break; }
				}
				if(ui == 0)
				{
					Assert(ctx->ui_count < R_MAX_WINDOWS);
					ui = ui_state_alloc();
					ctx->ui_windows[ctx->ui_count] = snaps[s].window;
					ctx->ui_states[ctx->ui_count]  = ui;
					ctx->ui_count += 1;
				}

				ui_select_state(ui);
				UI_EventList ui_events = ui_event_list_from_wm_events(pkt->arena, snaps[s].window, wm_events);
				ui_begin_build(snaps[s].window, snaps[s].client_size, snaps[s].mouse, &ui_events, 0, 0, 0, dt, dt);

				static DL_FileHandle ui_module = {0};
				static UI_Theme      ui_theme = {0};

				if (file_was_modified(editor_theme_file_name) || ui_theme_match(ui_theme, ui_theme_zero())) {
					ui_theme_load(&ui_theme, editor_theme_file_name);
				}
				if (file_was_modified(dynamic_ui_file_name))
				{
					if (dl_recompile(str8_lit_const("meson compile -C build")))
					{
						if (ui_module.u64[0] != 0)
						{
							dl_release_file(ui_module);
							ui_module = (DL_FileHandle){0};
							ui_func   = 0;
						}

						ui_module = dl_load_file(str8_lit_const("/home/bag/dev/window/build/libgame_module.so"));
						ui_func   = dl_load_function(ui_module, str8_lit("draw_editor_ui"));
					}
				}
				// --- UI Build ---
				if (ui_func != 0)
				{
					ui_func();
				}
				// ----------------

				ui_end_build();

				R_WindowPassNode *wp = r_frame_packet_push_window(pkt, snaps[s].window);
				ui_draw(pkt->arena, &wp->passes);
			}
		}

		lane_sync();
		if(lane_idx() == 0)
		{
			r_frame_ring_end_produce(ctx->ring);
		}
	}

	if(lane_idx() == 0)
	{
		for(u32 i = 0; i < ctx->ui_count; i += 1)
		{
			ui_state_release(ctx->ui_states[i]);
		}
	}
}

void
thread_entry(void *ptr)
{
	ThreadParams params = *(ThreadParams *)ptr;
	lane_ctx(params.lctx);

	RenderLoopCtx render_ctx = { .ring = params.ring };

	if(params.lctx.lane_idx == 0)
	{
		wm_init();
		r_init();

		WM_Window win = wm_window_open(r2f32p(0, 0, 800, 600), 0, str8_lit_const("yippe"));
		render_ctx.windows[0]   = win;
		render_ctx.equips[0]    = r_window_equip(win);
		render_ctx.window_count = 1;

		R_WindowSnapshot snap = {
			.window      = win,
			.client_size = v2i32(800, 600),
			.mouse       = wm_mouse_from_window(win),
		};
		r_frame_ring_publish_inputs(params.ring, &snap, 1, (WM_EventList){0});
	}

	lane_sync();

	if(params.lctx.lane_idx == 0)
	{
		render_loop(&render_ctx);
	}
	else
	{
		LaneCtx sim_lctx    = params.lctx;
		sim_lctx.lane_idx   = params.lctx.lane_idx - 1;
		sim_lctx.lane_count = params.lctx.lane_count - 1;
		sim_lctx.barrier    = params.sim_barrier;
		lane_ctx(sim_lctx);

		SimLoopCtx sim_ctx = {
			.ring    = params.ring,
			.prev_us = get_ms(),
		};
		sim_loop(&sim_ctx);
	}

	lane_ctx(params.lctx);
	lane_sync();

	if(lane_idx() == 0)
	{
		for(u32 i = 0; i < render_ctx.window_count; i += 1)
		{
			r_window_unequip(render_ctx.windows[i], render_ctx.equips[i]);
			wm_window_close(render_ctx.windows[i]);
		}
	}
}
