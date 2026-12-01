#include "base_vec.h"
#include "base_arena.h"
#include "base_core.h"

#define VECTOR_GROWTH_FACTOR	1.5

internal inline u64	get_pos_from_idx(Vector *v, u32 idx) {
	return (u64)idx * v->elem_size;
}

Vector	*_vector_init_internal(Vector *v, Arena *arena, u64 elem_size, u64 align, u64 initial_cap)
{
	v = arena_push(arena, sizeof(Vector), AlignOf(Vector), false);
	v->arena = arena;
	v->elem_size = elem_size;
	v->capacity = Max(initial_cap, 16);
	v->elems = arena_push(arena, elem_size * v->capacity, align, 0);
	v->used = 0;
	return v;
}

void	*_vector_get_internal(Vector *v, u32 index)
{
	Assert(index < v->capacity);
	return (((u8*)v->elems) + get_pos_from_idx(v, index));
}

void	*_vector_push_internal(Vector *v, const void *elem)
{
	if (v->used >= v->capacity) {
		u32	prev_capacity = v->capacity;
		u32	new_capacity = prev_capacity * VECTOR_GROWTH_FACTOR;
		arena_push(v->arena, (new_capacity - prev_capacity) * v->elem_size, 0, 0);
		v->capacity = new_capacity;
	}

	u64	byte_offset = get_pos_from_idx(v, v->used);
	memcpy(((u8 *)v->elems) + byte_offset, elem, v->elem_size);
	v->used++;
	return (((u8 *)v->elems) + byte_offset);
}

void	_vector_append_multiple_internal(Vector *v, u32 num_elems, const void *elems)
{
	u32	required_capacity = v->used + num_elems;
	if (required_capacity > v->capacity) {
		u32	prev_capacity = v->capacity;
		u32	new_capacity = v->capacity;
		while (required_capacity > new_capacity) new_capacity *= VECTOR_GROWTH_FACTOR;
		arena_push(v->arena, (new_capacity - prev_capacity) * v->elem_size, 0, 0);
		v->capacity = new_capacity;
	}

	u64	byte_offset = get_pos_from_idx(v, v->used);
	memcpy(((u8 *)v->elems) + byte_offset, elems, v->elem_size * num_elems);
	v->used += num_elems;
}

void	*_vector_pop_last_internal(Vector *v)
{
	Assert(v->used != 0);
	v->used--;
	return ((u8*)v->elems + get_pos_from_idx(v, v->used));
}

void	_vector_destroy_internal(Vector *v)
{
	arena_release(v->arena);
}

void	_vector_resize_internal(Vector *v, u64 size)
{
	u32	prev_capacity = v->capacity;
	u32	new_capacity = size;
	i32	diff = prev_capacity - new_capacity;
	if (diff < 0) {
		u64	push_amnt = (-diff) * v->elem_size;
		arena_push(v->arena, push_amnt, 0, 0);
	} else {
		u64	pop_amnt = diff * v->elem_size;
		arena_pop(v->arena, pop_amnt);
	}
	v->capacity = new_capacity;
	v->used = (v->used < new_capacity) ? v->used : new_capacity;
}

void	_vector_reset_internal(Vector *v)
{
	const u32	default_capacity = 16;
	_vector_resize_internal(v, default_capacity);
	v->used = 0;
}

bool	_vector_is_empty_internal(Vector *v)
{
	return v->used == 0;
}
