#ifndef RENDER_CORE_H
#define RENDER_CORE_H

#include "vk_core.h"
#include "base_types.h"
#include "gpu_types.h"

typedef struct R_Batch2DNode R_Batch2DNode;
struct R_Batch2DNode
{
	R_Batch2DNode *next;
	u8            *v;
	u64            byte_count;
	u64            byte_cap;
};

typedef struct R_Batch2DList
{
	R_Batch2DNode *first;
	R_Batch2DNode *last;
	u64            batch_count;
	u64            byte_count;
	u64            bytes_per_inst;
} R_Batch2DList;

typedef struct R_BatchGroup2DParams
{
	Rng2F32 clip;
} R_BatchGroup2DParams;

typedef struct R_BatchGroup2DNode R_BatchGroup2DNode;
struct R_BatchGroup2DNode
{
	R_BatchGroup2DNode  *next;
	R_Batch2DList        batches;
	R_BatchGroup2DParams params;
};

typedef struct R_BatchGroup2DList
{
	R_BatchGroup2DNode *first;
	R_BatchGroup2DNode *last;
	u64                 count;
} R_BatchGroup2DList;

typedef struct R_PassParams_UI
{
	Rng2F32            viewport;
	Rng2F32            clip;
	R_BatchGroup2DList rects;
} R_PassParams_UI;

typedef enum R_PassKind
{
	R_PassKind_Null,
	R_PassKind_UI,
	// TODO(render): R_PassKind_World3D, R_PassKind_Shadow, etc.
	R_PassKind_COUNT,
} R_PassKind;

typedef struct R_Pass
{
	R_PassKind kind;
	union
	{
		void            *params;
		R_PassParams_UI *params_ui;
	};
} R_Pass;

typedef struct R_PassNode R_PassNode;
struct R_PassNode
{
	R_PassNode *next;
	R_Pass      v;
};

typedef struct R_PassList
{
	R_PassNode *first;
	R_PassNode *last;
	u64         count;
} R_PassList;

#define R_MAX_WINDOWS       16
#define R_MAX_WINDOW_EVENTS 128

typedef struct R_WindowSnapshot
{
	WM_Window window;
	Vec2I32   client_size;
	Vec2F32   mouse;
} R_WindowSnapshot;

typedef struct R_WindowPassNode R_WindowPassNode;
struct R_WindowPassNode
{
	R_WindowPassNode *next;
	WM_Window         window;
	R_PassList        passes;
};

typedef struct R_WindowPassList
{
	R_WindowPassNode *first;
	R_WindowPassNode *last;
	u64               count;
} R_WindowPassList;

typedef struct R_FramePacket
{
	Arena             *arena;
	R_WindowPassList  window_passes;
	bool              spawn_window_requested;
} R_FramePacket;

typedef struct R_FrameRing
{
	Mutex            mutex;
	CondVar          sim_cv;
	CondVar          render_cv;

	R_FramePacket    slots[R_VK_MAX_FRAMES_IN_FLIGHT];
	u64              write_idx;
	u64              read_idx;
	bool             quit;

	// Authoritative active window snapshot (written by Lane 0 under mutex, read by Sim)
	Arena           *event_arenas[R_VK_MAX_FRAMES_IN_FLIGHT];
	u32              write_event_arena_idx;
	WM_EventList     queued_events;
	R_WindowSnapshot active_windows[R_MAX_WINDOWS];
	u32              active_window_count;
} R_FrameRing;

void	r_frame_ring_init(R_FrameRing *ring);
void	r_frame_ring_release(R_FrameRing *ring);

R_FramePacket *r_frame_ring_begin_produce(R_FrameRing *ring);
void r_frame_ring_end_produce(R_FrameRing *ring);
R_FramePacket * r_frame_ring_begin_consume(R_FrameRing *ring);
void r_frame_ring_end_consume(R_FrameRing *ring);
void r_frame_ring_signal_quit(R_FrameRing *ring);

R_WindowPassNode * r_frame_packet_push_window(R_FramePacket *pkt, WM_Window window);
void r_frame_ring_set_active_windows(R_FrameRing *ring, R_WindowSnapshot *windows, u32 count);
u32 r_frame_ring_get_active_windows(R_FrameRing *ring, R_WindowSnapshot *out_windows);
void r_frame_ring_publish_inputs(R_FrameRing *ring, R_WindowSnapshot *windows, u32 count, WM_EventList events);
u32 r_frame_ring_consume_inputs(R_FrameRing *ring, R_WindowSnapshot *out_windows, WM_EventList *out_events);

#define R_BATCH2D_CHUNK_CAP 256

R_Pass *r_pass_from_list(Arena *arena, R_PassList *list, R_PassKind kind);
R_Rect2DInst *r_batch_group_2d_push_rect(Arena *arena, R_BatchGroup2DList *list, Rng2F32 clip, u32 tex_id, u32 sampler_id);

#endif // !RENDER_CORE_H
