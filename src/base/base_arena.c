#include "base_arena.h"
#include "base_core.h"
#include <string.h>

Arena	*arenaAlloc_(ArenaParams *params)
{
	u64	reserve_size = params->reserve_size;
	u64	commit_size = params->commit_size;

	// Round up the sizes
	void	*base;
	if (params->flags & ArenaFlag_LargePages) {
		NotImplemented;
	} else {
		reserve_size = AlignPow2(reserve_size, getSystemInfo().page_size);
		commit_size = AlignPow2(commit_size, getSystemInfo().page_size);
	}

	// Commit the memory
	if (params->flags & ArenaFlag_LargePages) {
		NotImplemented;
	} else {
		base = reserve_memory(reserve_size);
		commit_memory(base, commit_size);
	}

	// Setup the header
	Arena	*arena	= base;
	arena->pos 	= ARENA_HEADER_SIZE;
	arena->current	= arena;
	arena->prev	= 0;
	arena->flags	= params->flags;
	arena->cmt_size	= commit_size;
	arena->res_size	= reserve_size;
	arena->base_pos	= 0;
	arena->cmt	= commit_size;
	arena->res	= reserve_size;

	return arena;
}

void	arena_release(Arena *arena)
{
	for (Arena *n = arena->current, *prev = 0; n != 0; n = prev) {
		prev = n->prev;
		release_memory(n, n->res);
	}
}

void	*arena_push(Arena *arena, u64 size, u64 align, bool zero)
{
	Arena	*cur = arena->current;
	u64	pre_push_pos = AlignPow2(cur->pos, align);
	u64	post_push_pos = pre_push_pos + size;

	u64	size_to_zero = 0;
	if (zero) {
		// Only zero memory that was commited before and might contain garbage
		size_to_zero = pre_push_pos < cur->cmt ? Min(cur->cmt, post_push_pos) - pre_push_pos : 0;
	}

	// Need new arena
	if(cur->res < post_push_pos && !(arena->flags & ArenaFlag_NoChain))
	{
		Arena *new_block = 0;
		u64 res_size = arena->res_size;
		u64 cmt_size = arena->cmt_size;
		if(size + ARENA_HEADER_SIZE > res_size)
		{
			res_size = AlignPow2(size + ARENA_HEADER_SIZE, align);
			cmt_size = AlignPow2(size + ARENA_HEADER_SIZE, align);
		}
		new_block = arena_alloc(.reserve_size = res_size,
			.commit_size  = cmt_size,
			.flags        = arena->flags,);

		size_to_zero = 0;

		new_block->base_pos = cur->base_pos + cur->res;
		new_block->prev = cur;
		arena->current = new_block;

		cur = new_block;
		pre_push_pos = AlignPow2(cur->pos, align);
		post_push_pos = pre_push_pos + size;
	}

	// Need to commit more
	if (cur->cmt < post_push_pos) {
		// round post pos to page boundary
		u64 cmt_pst_aligned = post_push_pos + cur->cmt_size-1;
		cmt_pst_aligned -= cmt_pst_aligned % cur->cmt_size;

		// Get amount of bytes to commit
		u64 cmt_pst_clamped = ClampTop(cmt_pst_aligned, cur->res);
		u64 cmt_size = cmt_pst_clamped - cur->cmt;
		u8 *cmt_ptr = (u8*)cur + cur->cmt;
		if (cur->flags & ArenaFlag_LargePages) {
			NotImplemented;
		} else {
			commit_memory(cmt_ptr, cmt_size);
		}
		cur->cmt = cmt_pst_clamped;
	}

	void	*result = 0;
	if (cur->cmt >= post_push_pos) {
		result = (u8*)cur + pre_push_pos;
		cur->pos = post_push_pos;
		memset(result, 0, size_to_zero);
	}

	return result;
}

u64	arena_pos(Arena *arena)
{
	Arena *cur = arena->current;
	u64	pos = cur->base_pos + cur->pos;
	return pos;
}

void	arena_pop_to(Arena *arena, u64 pos)
{
	u64	real_pos = ClampBot(ARENA_HEADER_SIZE, pos);
	Arena	*cur = arena->current;

	// Release all arenas down to the one where the real pos is
	for (Arena *prev = 0; cur->base_pos > real_pos; cur = prev) {
		prev = cur->prev;
		release_memory(cur, cur->cmt);
	}

	arena->current = cur;
	u64	new_pos = real_pos - cur->base_pos;
	AssertAlways(new_pos <= cur->pos);
	cur->pos = new_pos;
}

void	arena_pop(Arena *arena, u64 amount)
{
	u64	pos_old = arena_pos(arena);
	if (amount < pos_old) {
		arena_pop_to(arena, pos_old - amount);
	}
}

void	arena_clear(Arena *arena)
{
	arena_pop_to(arena, 0);
}

Temp temp_begin(Arena *arena)
{
	u64 pos = arena_pos(arena);
	Temp temp = {arena, pos};
	return temp;
}

void temp_end(Temp temp)
{
	arena_pop_to(temp.arena, temp.pos);
}
