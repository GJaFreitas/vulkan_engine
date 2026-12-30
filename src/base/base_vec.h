#pragma once

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "base_types.h"
#include "base_arena.h"

//
// Typechecked generic data structures:
// https://danielchasehooper.com/posts/typechecked-generic-c-data-structures/
//

typedef struct Vector
{
	Arena		*arena;
	void		*elems;

	u64		elem_size;	// The size of each element
	u32		capacity;	// The amount of elements that can be inserted into the vector
	u32		used;		// How many elements have already been inserted
}	Vector;

#define Vector(T) \
	union { \
		Vector vec; \
		T *payload; \
	}

/* Internal API Declarations */
Vector	*_vector_init_internal(Vector *v, Arena *arena, u64 elem_size, u64 align, u64 initial_cap);
void	*_vector_get_internal(Vector *v, u32 index);
void	*_vector_push_internal(Vector *v, const void *elem);
void	_vector_append_multiple_internal(Vector *v, u32 num_elems, const void *elems);
void	*_vector_pop_last_internal(Vector *v);
void	_vector_destroy_internal(Vector *v);
void	_vector_resize_internal(Vector *v, u64 size);
void	_vector_reset_internal(Vector *v);
bool	_vector_is_empty_internal(Vector *v);

/* Type-Safe Macro Interface */

#define vector_init(v, arena, cap) \
	_vector_init_internal(&(v)->vec, (arena), sizeof(*(v)->payload), AlignOf(__typeof__(*(v)->payload)), (cap))

#define vector_get(v, index) \
	((__typeof__((v)->payload))_vector_get_internal(&(v)->vec, (index)))

#define vector_push(v, elem_ptr) \
	((__typeof__((v)->payload))_vector_push_internal( \
		&(v)->vec, \
		(1 ? (elem_ptr) : (v)->payload) \
	))

#define vector_push_many(v, num_elems, elems_ptr) \
	_vector_append_multiple_internal( \
		&(v)->vec, \
		(num_elems), \
		(1 ? (elems_ptr) : (v)->payload) \
	)

#define vector_pop_last(v) \
	((__typeof__((v)->payload))_vector_pop_last_internal(&(v)->vec))

#define vector_destroy(v) \
	_vector_destroy_internal(&(v)->vec)

#define vector_resize(v, size) \
	_vector_resize_internal(&(v)->vec, (size))

#define vector_reset(v) \
	_vector_reset_internal(&(v)->vec)

#define vector_is_empty(v) \
	_vector_is_empty_internal(&(v)->vec)

#define vector_count(v) (((Vector *)(v))->used)

#define vector_elements(v) (((Vector *)(v))->elems)
