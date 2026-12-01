#include "base_thread_ctx.h"
#include "base_arena.h"
#include "base_core.h"
#include <string.h>

thread_static	TCTX *tctx_thread_local;

TCTX	*tctx_alloc(void)
{
	Arena	*arena0 = arena_alloc();

	TCTX	*tctx = push_array(arena0, TCTX, 1);
	tctx->arenas[0] = arena0;
	tctx->arenas[1] = arena_alloc();
	tctx->lane_ctx.lane_count = 1;
	return tctx;
}

void	tctx_release(TCTX *tctx)
{
	arena_release(tctx->arenas[1]);
	arena_release(tctx->arenas[0]);
}

void	tctx_select(TCTX *tctx)
{
	tctx_thread_local = tctx;
}

TCTX	*tctx_selected(void)
{
	return tctx_thread_local;
}

void	tctx_set_thread_name(String8 name)
{
	TCTX	*tctx = tctx_thread_local;

	tctx->thread_name_size = Min(name.size, sizeof(tctx->thread_name));
	memcpy(tctx->thread_name, name.str, tctx->thread_name_size);
}

String8	tctx_get_thread_name(void)
{
	TCTX	*tctx = tctx_thread_local;

	String8	result = str8(tctx->thread_name, tctx->thread_name_size);
	return result;
}

////////////////////////
// Thread scratch arenas

Arena *tctx_get_scratch(Arena **conflicts, u64 count)
{
	TCTX	*tctx = tctx_thread_local;
	Arena	*result = 0;

	for (u64 i = 0; i < ArrayCount(tctx->arenas); i++) {
		Arena	*candidate = tctx->arenas[i];
		bool	has_conflict = false;
		for (u64 j = 0; j < count; j++) {
			if (candidate == conflicts[j]) {
				has_conflict = true;
				break;
			}
		}

		if (!has_conflict) {
			result = candidate;
			break;
		}
	}
	return result;
}

///////////////
// Thread lanes

// Returns previous lane ctx for restoration purposes
LaneCtx tctx_set_lane_ctx(LaneCtx lane_ctx)
{
	TCTX	*tctx = tctx_thread_local;
	LaneCtx	restore = tctx->lane_ctx;
	tctx->lane_ctx = lane_ctx;
	return restore;
}

void tctx_lane_barrier_wait(void *broadcast_ptr, u64 broadcast_size, u64 broadcast_src_lane_idx)
{
	TCTX	*tctx = tctx_thread_local;

	u64	broadcast_size_clamped = ClampTop(broadcast_size, sizeof(tctx->lane_ctx.broadcast_memory[0]));
	// Only 1 lane is broadcasting
	if (broadcast_ptr != 0 && lane_idx() == broadcast_src_lane_idx) {
		memcpy(tctx->lane_ctx.broadcast_memory, broadcast_ptr, broadcast_size_clamped);
	}

	barrier_wait(tctx->lane_ctx.barrier);

	if (broadcast_ptr != 0 && lane_idx() != broadcast_src_lane_idx) {
		memcpy(broadcast_ptr, tctx->lane_ctx.broadcast_memory, broadcast_size_clamped);
	}

	if (broadcast_ptr != 0) {
		barrier_wait(tctx->lane_ctx.barrier);
	}
}

////////////////
// Access Scopes

Access *access_open(void)
{

}

void access_close(Access *access)
{

}

void access_touch(Access *access, AccessPt *pt, CondVar cv)
{

}

////////////////
// Access points

bool access_pt_is_expired_(AccessPt *pt, AccessPtExpireParams *params)
{

}
