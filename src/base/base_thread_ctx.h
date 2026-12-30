#ifndef BASE_THREAD_CTX_H
#define BASE_THREAD_CTX_H

#include "base_core.h"
#include "base_thread.h"
#include "base_arena.h"
#include "base_math.h"
#include "base_str.h"

////////////////////////////////
// Access scopes

typedef struct AccessPt
{
	u64 access_refcount;
	u64 last_time_touched_us;
	u64 last_update_idx_touched;
}	AccessPt;

typedef struct AccessPtExpireParams
{
	u64 time;
	u64 update_idxs;
}	AccessPtExpireParams;

typedef struct Touch	Touch;
struct Touch
{
	Touch *next;
	AccessPt *pt;
	CondVar cv;
};

typedef struct Access	Access;
struct Access
{
	Access *next;
	Touch *top_touch;
};

typedef struct LaneCtx
{
	u64 lane_idx;
	u64 lane_count;
	Barrier barrier;
	u64 *broadcast_memory;
}	LaneCtx;


///////////////////////
// Total thread context

typedef struct TCTX
{
	Arena	*arenas[2];

	u8	thread_name[32];
	u64	thread_name_size;

	LaneCtx	lane_ctx;

	Arena	*access_arena;
	Access	*first_access;
	Touch	*free_touch;

	u64	*progress_counter_ptr;
	u64	*progress_target_ptr;
}	TCTX;
extern thread_static	TCTX *tctx_thread_local;

TCTX	*tctx_alloc(void);
void	tctx_release(TCTX *tctx);
void	tctx_select(TCTX *tctx);
TCTX	*tctx_selected(void);

void	tctx_set_thread_name(String8 name);
String8	tctx_get_thread_name(void);


////////////////////////
// Thread scratch arenas

Arena	*tctx_get_scratch(Arena **conflicts, u64 count);
#define	scratch_begin(conflicts, count) temp_begin(tctx_get_scratch((conflicts), (count)))
#define	scratch_end(scratch) temp_end(scratch)

///////////////
// Thread lanes

LaneCtx	tctx_set_lane_ctx(LaneCtx lane_ctx);
void	tctx_lane_barrier_wait(void *broadcast_ptr, u64 broadcast_size, u64 broadcast_src_lane_idx);
#define	lane_idx() (tctx_selected()->lane_ctx.lane_idx)
#define	lane_count() (tctx_selected()->lane_ctx.lane_count)
#define	lane_from_task_idx(idx) ((idx)%lane_count())
#define	lane_ctx(ctx) tctx_set_lane_ctx((ctx))
#define	lane_sync() tctx_lane_barrier_wait(0, 0, 0)
#define	lane_sync_u64(ptr, src_lane_idx) tctx_lane_barrier_wait((ptr), sizeof(*(ptr)), (src_lane_idx))
#define	lane_range(count) range_from_n_idx_n_count_m_count(lane_idx(), lane_count(), (count))

//////////
// Mutexes

Mutex	mutex_alloc(void);
void	mutex_release(Mutex mutex);
void	mutex_take(Mutex mutex);
void	mutex_drop(Mutex mutex);

///////////////////
// Conditional vars

CondVar	cond_var_alloc(void);
void	cond_var_release(CondVar cv);
bool	cond_var_wait(CondVar cv, Mutex mtx, u64 endt_us);
void	cond_var_signal(CondVar cv);
void	cond_var_broadcast(CondVar cv);

////////////////
// Access Scopes

Access	*access_open(void);
void	access_close(Access *access);
void	access_touch(Access *access, AccessPt *pt, CondVar cv);

////////////////
// Access points

bool	access_pt_is_expired_(AccessPt *pt, AccessPtExpireParams *params);
#define	access_pt_is_expired(pt, ...) access_pt_is_expired_((pt), &(AccessPtExpireParams){.time = 2000000, .update_idxs = 2, __VA_ARGS__})

////////////////////
// Progress counters

#define	set_progress_ptr(ptr) (tctx_selected()->progress_counter_ptr = (ptr))
#define	set_progress_target_ptr(ptr) (tctx_selected()->progress_target_ptr = (ptr))
#define	set_progress(val) (tctx_selected()->progress_counter_ptr ? ins_atomic_u64_eval_assign(tctx_selected()->progress_counter_ptr, (val)) : (void)0)
#define	add_progress(val) (tctx_selected()->progress_counter_ptr ? ins_atomic_u64_add_eval(tctx_selected()->progress_counter_ptr, (val)) : (void)0)
#define	set_progress_target(val) (tctx_selected()->progress_target_ptr ? ins_atomic_u64_eval_assign(tctx_selected()->progress_target_ptr, (val)) : (void)0)


#endif // !BASE_THREAD_CTX_H
