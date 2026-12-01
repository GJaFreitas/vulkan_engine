#ifndef HEAP_INC_H
#define HEAP_INC_H

#include "base_core.h"
#include "base_log.h"
#include <stdint.h>

typedef struct HeapParams
{
	u64	reserve_size;
	u64	commit_size;
}
HeapParams;

typedef struct HeapEntry
{
	u8	bytes[3];
}	HeapEntry;

// kind of like a pool but for 64k blocks. When more than 64k is asked for
// it returns 2 blocks or more as needed
typedef struct Heap
{
	u32		num_slots;
	HeapEntry	*blocks;
	u8*		mem;

	u32		hint;
	u32		free_blocks;

	u64		res_size;
	u64		cmt_data;
}
Heap;

#define heap_default_reserve_size MB(64)
#define heap_default_commit_size  KB(64)
#define heap_default_flags        0

Heap	*heapCreate_(HeapParams *params);
#define	heapCreate(...) heapCreate_(&(HeapParams){\
	.reserve_size = heap_default_reserve_size,\
	.commit_size = heap_default_commit_size,\
})

void	*heapAlloc(Heap *heap, u64 size, bool zero);
void	heapFree(Heap *heap, void *mem);
void	*heapRealloc(Heap *heap, void *original, u64 new_size, bool zero);
void	heapReset(Heap *heap);
u64	heapGetRealAllocationSize(Heap *heap, void *ptr);

#endif // !HEAP_INC_H
