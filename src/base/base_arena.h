#ifndef ARENA_INC_H
#define ARENA_INC_H

#include "base_core.h"

typedef u64	ArenaFlags;
enum
{
	ArenaFlag_NoChain    = (1 << 0),
	ArenaFlag_LargePages = (1 << 1),
};

typedef struct ArenaParams
{
	ArenaFlags	flags;
	u64		reserve_size;
	u64		commit_size;
}
ArenaParams;

#define ARENA_HEADER_SIZE	128

typedef struct Arena	Arena;
struct Arena
{
	Arena		*prev;
	Arena		*current;
	ArenaFlags	flags;
	u64		cmt_size;
	u64		res_size;
	u64		base_pos;
	u64		pos;
	u64		cmt;
	u64		res;
};
StaticAssert(sizeof(Arena) <= ARENA_HEADER_SIZE);

typedef struct Temp
{
	Arena	*arena;
	u64	pos;
}	Temp;

#define arena_default_reserve_size MB(64)
#define arena_default_commit_size  KB(64)
#define arena_default_flags        0

/////////////////////////////////
// Arena creation and destruction
Arena	*arenaAlloc_(ArenaParams *params);
#define arena_alloc(...) arenaAlloc_(&(ArenaParams){\
	.reserve_size = arena_default_reserve_size,\
	.commit_size = arena_default_commit_size,\
	.flags = arena_default_flags,\
	__VA_ARGS__})
void	arena_release(Arena *arena);

// Push and pop funcs
void	*arena_push(Arena *arena, u64 size, u64 align, bool zero);
u64	arena_pos(Arena *arena);
void	arena_pop_to(Arena *arena, u64 pos);
void	arena_pop(Arena *arena, u64 amount);
void	arena_clear(Arena *arena);

// push helper macros
#define push_array_no_zero_aligned(a, T, c, align) (T *)arena_push((a), sizeof(T)*(c), (align), (0))
#define push_array_aligned(a, T, c, align) (T *)arena_push((a), sizeof(T)*(c), (align), (1))
#define push_array_no_zero(a, T, c) push_array_no_zero_aligned(a, T, c, Max(8, AlignOf(T)))
#define push_array(a, T, c) push_array_aligned(a, T, c, Max(8, AlignOf(T)))

Temp temp_begin(Arena *arena);
void temp_end(Temp temp);

#endif // !ARENA_INC_H
