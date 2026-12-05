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
