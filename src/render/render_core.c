#include "render_core.h"

void r_frame_ring_init(R_FrameRing *ring)
{
	MemoryZeroStruct(ring);
	ring->mutex     = mutex_alloc();
	ring->sim_cv    = cond_var_alloc();
	ring->render_cv = cond_var_alloc();
	for(u32 i = 0; i < R_VK_MAX_FRAMES_IN_FLIGHT; i += 1)
	{
		ring->slots[i].arena = arena_alloc();
		ring->event_arenas[i] = arena_alloc();
	}
}

void r_frame_ring_release(R_FrameRing *ring)
{
	for(u32 i = 0; i < R_VK_MAX_FRAMES_IN_FLIGHT; i += 1)
	{
		arena_release(ring->slots[i].arena);
	}
	cond_var_release(ring->render_cv);
	cond_var_release(ring->sim_cv);
	mutex_release(ring->mutex);
}

// Called by Sim Thread (Thread 0)
R_FramePacket *r_frame_ring_begin_produce(R_FrameRing *ring)
{
	mutex_take(ring->mutex);
	while((ring->write_idx - ring->read_idx) >= R_VK_MAX_FRAMES_IN_FLIGHT && !ring->quit)
	{
		cond_var_wait(ring->sim_cv, ring->mutex, UINT64_MAX);
	}
	mutex_drop(ring->mutex);

	if(ring->quit)
	{
		return 0;
	}

	R_FramePacket *pkt = &ring->slots[ring->write_idx % R_VK_MAX_FRAMES_IN_FLIGHT];
	arena_clear(pkt->arena);
	MemoryZeroStruct(&pkt->window_passes);
	return pkt;
}

void r_frame_ring_end_produce(R_FrameRing *ring)
{
	mutex_take(ring->mutex);
	ring->write_idx += 1;
	mutex_drop(ring->mutex);
	cond_var_signal(ring->render_cv);
}

// Called by Render Thread (Thread 1)
R_FramePacket * r_frame_ring_begin_consume(R_FrameRing *ring)
{
	mutex_take(ring->mutex);
	while((ring->write_idx - ring->read_idx) == 0 && !ring->quit)
	{
		cond_var_wait(ring->render_cv, ring->mutex, UINT64_MAX);
	}
	bool quit = ring->quit && ((ring->write_idx - ring->read_idx) == 0);
	mutex_drop(ring->mutex);

	if(quit)
	{
		return 0;
	}

	return &ring->slots[ring->read_idx % R_VK_MAX_FRAMES_IN_FLIGHT];
}

void r_frame_ring_end_consume(R_FrameRing *ring)
{
	mutex_take(ring->mutex);
	ring->read_idx += 1;
	mutex_drop(ring->mutex);
	cond_var_signal(ring->sim_cv);
}

void r_frame_ring_signal_quit(R_FrameRing *ring)
{
	mutex_take(ring->mutex);
	ring->quit = true;
	mutex_drop(ring->mutex);
	cond_var_broadcast(ring->render_cv);
	cond_var_broadcast(ring->sim_cv);
}

R_WindowPassNode * r_frame_packet_push_window(R_FramePacket *pkt, WM_Window window)
{
	R_WindowPassNode *node = push_array(pkt->arena, R_WindowPassNode, 1);
	node->window = window;
	SLLQueuePush(pkt->window_passes.first, pkt->window_passes.last, node);
	pkt->window_passes.count += 1;
	return node;
}

void r_frame_ring_set_active_windows(R_FrameRing *ring, R_WindowSnapshot *windows, u32 count)
{
	Assert(count <= R_MAX_WINDOWS);
	mutex_take(ring->mutex);
	ring->active_window_count = count;
	if(count > 0)
	{
		MemoryCopy(ring->active_windows, windows, sizeof(R_WindowSnapshot) * count);
	}
	mutex_drop(ring->mutex);
}

u32 r_frame_ring_get_active_windows(R_FrameRing *ring, R_WindowSnapshot *out_windows)
{
	mutex_take(ring->mutex);
	u32 count = ring->active_window_count;
	if(count > 0)
	{
		MemoryCopy(out_windows, ring->active_windows, sizeof(R_WindowSnapshot) * count);
	}
	mutex_drop(ring->mutex);
	return count;
}

internal bool r_rng2f32_match(Rng2F32 a, Rng2F32 b)
{
	return (a.x0 == b.x0) && (a.y0 == b.y0) && (a.x1 == b.x1) && (a.y1 == b.y1);
}

R_Pass * r_pass_from_list(Arena *arena, R_PassList *list, R_PassKind kind)
{
	R_PassNode *node = list->last;
	if(node == 0 || node->v.kind != kind)
	{
		node = push_array(arena, R_PassNode, 1);
		node->v.kind = kind;
		switch(kind)
		{
			default: break;
			case R_PassKind_UI:
			{
				node->v.params_ui = push_array(arena, R_PassParams_UI, 1);
			} break;
		}
		SLLQueuePush(list->first, list->last, node);
		list->count += 1;
	}
	return &node->v;
}

R_Rect2DInst * r_batch_group_2d_push_rect(Arena *arena, R_BatchGroup2DList *list, Rng2F32 clip, u32 tex_id, u32 sampler_id)
{
	// 1. Find or create a BatchGroup matching (clip, tex_id, sampler_id)
	R_BatchGroup2DNode *group = list->last;
	if(group == 0 ||
	   !r_rng2f32_match(group->params.clip, clip))
	{
		group = push_array(arena, R_BatchGroup2DNode, 1);
		group->params.clip       = clip;
		group->batches.bytes_per_inst = sizeof(R_Rect2DInst);
		SLLQueuePush(list->first, list->last, group);
		list->count += 1;
	}

	// 2. Find or allocate a chunked R_Batch2DNode with free capacity
	R_Batch2DNode *batch = group->batches.last;
	if(batch == 0 || (batch->byte_count + sizeof(R_Rect2DInst)) > batch->byte_cap)
	{
		u64 cap = R_BATCH2D_CHUNK_CAP * sizeof(R_Rect2DInst);
		batch = push_array(arena, R_Batch2DNode, 1);
		batch->v        = push_array(arena, u8, cap);
		batch->byte_cap = cap;
		SLLQueuePush(group->batches.first, group->batches.last, batch);
		group->batches.batch_count += 1;
	}

	// 3. Carve out one zero-initialized R_Rect2DInst and bump byte counts
	R_Rect2DInst *inst = (R_Rect2DInst *)(batch->v + batch->byte_count);
	MemoryZeroStruct(inst);
	inst->tex_id     = tex_id;
	inst->sampler_id = sampler_id;

	batch->byte_count          += sizeof(R_Rect2DInst);
	group->batches.byte_count  += sizeof(R_Rect2DInst);
	return inst;
}

void r_frame_ring_publish_inputs(R_FrameRing *ring, R_WindowSnapshot *windows, u32 count, WM_EventList events)
{
	Assert(count <= R_MAX_WINDOWS);
	mutex_take(ring->mutex);

	ring->active_window_count = count;
	if(count > 0)
	{
		MemoryCopy(ring->active_windows, windows, sizeof(R_WindowSnapshot) * count);
	}

	Arena *dst_arena = ring->event_arenas[ring->write_event_arena_idx];
	for(WM_Event *ev = events.first; ev != 0; ev = ev->next)
	{
		WM_Event *copy = push_array(dst_arena, WM_Event, 1);
		*copy = *ev;
		copy->next = 0;
		copy->prev = 0;
		MemoryZeroStruct(&copy->strings);
		for(String8Node *sn = ev->strings.first; sn != 0; sn = sn->next)
		{
			str8_list_push(dst_arena, &copy->strings, str8_copy(dst_arena, sn->string));
		}
		DLLPushBack(ring->queued_events.first, ring->queued_events.last, copy);
		ring->queued_events.count += 1;
	}

	mutex_drop(ring->mutex);
}

u32 r_frame_ring_consume_inputs(R_FrameRing *ring, R_WindowSnapshot *out_windows, WM_EventList *out_events)
{
	mutex_take(ring->mutex);

	u32 count = ring->active_window_count;
	if(count > 0)
	{
		MemoryCopy(out_windows, ring->active_windows, sizeof(R_WindowSnapshot) * count);
	}

	// Hand off accumulated events and flip write arena (clearing the older one)
	*out_events = ring->queued_events;
	MemoryZeroStruct(&ring->queued_events);
	ring->write_event_arena_idx ^= 1;
	arena_clear(ring->event_arenas[ring->write_event_arena_idx]);

	mutex_drop(ring->mutex);
	return count;
}
