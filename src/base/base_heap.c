#include "base_heap.h"
#include "base_core.h"

internal u32	heap_left_shift;

///////////////////
// Helper functions

internal inline u32	entry_size(u32 val) {
	return (val & bitmask23);
}

internal inline bool	entry_is_used(u32 val) {
	return (val & bit24);
}

internal inline u32	get_value_from_entry(HeapEntry e) {
	return (u32)((u32)e.bytes[2] << 16) | ((u32)e.bytes[1] << 8) | ((u32)e.bytes[0]);
}

internal inline void	compose_entry_value(u32 size, bool used, u8 bytes[3]) {
	bytes[0] = size;
	bytes[1] = size >> 8;
	bytes[2] = size >> 16;
	if (used) bytes[2] |= bit8;
}

////////////////////////
// User facing functions

Heap	*heapCreate_(HeapParams *params)
{
	heap_left_shift = __builtin_ctz(getSystemInfo().page_size);
	// Round size up to page boundary
	u64	size_round = AlignPow2(params->reserve_size, getSystemInfo().page_size);
	// Get slot count
	u64	num_slots = size_round >> heap_left_shift;
	// Total slot metadata size
	u64	heap_entries_size = num_slots * sizeof(HeapEntry);
	// Total metadata size
	u64	bytes_for_metadata = AlignPow2(heap_entries_size + sizeof(Heap), getSystemInfo().page_size);
	// Total size = metada size + rounded up size
	u64	reserve_size = AlignPow2(bytes_for_metadata + size_round, getSystemInfo().page_size);
	u64	commit_size = AlignPow2(bytes_for_metadata + params->commit_size, getSystemInfo().page_size);

	Heap	*heap = reserve_memory(reserve_size);
	commit_memory(heap, commit_size);
	heap->blocks = (HeapEntry *)((u8 *)heap + sizeof(Heap));
	heap->mem = (u8 *)heap + bytes_for_metadata;
	heap->num_slots = num_slots;
	heap->free_blocks = num_slots;
	heap->hint = 0;
	heap->res_size = reserve_size;
	heap->cmt_data = commit_size - bytes_for_metadata;
	return heap;
}

// Returns the first space where 'block_count' fits
internal i32	get_available_entry(Heap *heap, u32 block_count)
{
	const i32	search_start = heap->hint;
	i32		i = search_start;
	u32		slots_checked = 0;

	// Wrap around search
	do {
		HeapEntry	entry = heap->blocks[i];
		u32		entry_value = get_value_from_entry(entry);

		// bit24 holds 'entry is used'
		// Check if block is free
		if (!(entry_value & bit24)) {
			bool		fits = true;
			const i32	run_start = i;
			// Check if there is enough space left
			if (run_start + block_count > heap->num_slots) {
				// eg. hint = 90 num_slots = 100 and block
				// count = 11, run_start + block_count = 101
				// and we should end the search since there
				// will be no space
				slots_checked += (heap->num_slots - run_start);
				if (slots_checked >= heap->num_slots) return -1;
				i = 0;
			} else {
				if (slots_checked + block_count > heap->num_slots) return -1;
				i32	jump = 0;
				for (u32 j = 0; j < block_count; j++) {
					const i32	idx = run_start + j;
					HeapEntry	check_entry = heap->blocks[idx];
					i32		value = get_value_from_entry(check_entry);
					if (value & bit24) {
						fits = false;
						jump = idx + (value & bitmask23);
						break;
					}
				}
				if (fits) {
					// Mark blocks as used
					for (u32 j = 0; j < block_count; j++) {
						HeapEntry	*to_mark = &heap->blocks[run_start + j];
						compose_entry_value(0, true, to_mark->bytes);
					}
					heap->hint = (run_start + block_count) != heap->num_slots ? run_start + block_count : 0;
					HeapEntry	*first_entry = &heap->blocks[run_start];
					compose_entry_value(block_count, 1, first_entry->bytes);
					return (run_start);
				}
				// Didnt fit for some reason
				if (jump) { // Didnt fit because there was a used block, jump to end of said block
					u32	jump_distance = jump - run_start;
					slots_checked += jump_distance;
					if (slots_checked >= heap->num_slots) return -1;
					i = jump % heap->num_slots;
				}
			}
		}
		else {
			u32	entry_size = entry_value & bitmask23;
			slots_checked += entry_size;
			if (slots_checked >= heap->num_slots) return -1;
			i = (i + entry_size) % heap->num_slots;
		}

	}	while (slots_checked <= heap->num_slots);
	// Wrapped all the way around and found nothing
	return (-1);
}

void	*heapAlloc(Heap *heap, u64 size, bool zero)
{
	const u64	allocation_size = AlignPow2(size, getSystemInfo().page_size);
	const u32	block_count = allocation_size >> heap_left_shift;

	if (heap->free_blocks < block_count) {
		return (NULL);
	}


	i32	empty_idx = get_available_entry(heap, block_count);
	if (empty_idx == -1) {
		return (NULL);
	}

	// Found entry and everything has went well, check if more memory needs to be commited
	u64	required_commit = (empty_idx + block_count) << heap_left_shift;
	if (required_commit > heap->cmt_data) {
		u64	commit_diff = required_commit - heap->cmt_data;
		// Round up commit_diff to page boundary if necessary
		commit_diff = AlignPow2(commit_diff, getSystemInfo().page_size);
		
		commit_memory(heap->mem + heap->cmt_data, commit_diff);
		heap->cmt_data += commit_diff;
	}

	heap->free_blocks -= block_count;
	void	*result = &heap->mem[empty_idx << heap_left_shift];
	if (zero) {
		memset(result, 0, allocation_size);
	}
	return (result);
}

void	heapFree(Heap *heap, void *mem)
{
	const u8	*heap_mem = heap->mem;
	const u64	offset = (u8 *)mem - heap_mem;
	const u32	block_idx = offset >> heap_left_shift;

	if (offset % getSystemInfo().page_size != 0) {
		exit(1);
	}

	u32	entry_val = get_value_from_entry(heap->blocks[block_idx]);

	if (!entry_is_used(entry_val)) {
		exit(1);
	}

	const u32	blk_count = entry_size(entry_val);
	for (u32 i = 0; i < blk_count; i++) {
		const u32	idx = block_idx + i;
		compose_entry_value(0, false, heap->blocks[idx].bytes);
	}
	heap->free_blocks += blk_count;
}

void	*heapRealloc(Heap *heap, void *original, u64 new_size, bool zero)
{

	const u8	*heap_mem = heap->mem;
	const u64	offset = (u8 *)original - heap_mem;
	const u32	orig_block_idx = offset >> heap_left_shift;

	if (offset % getSystemInfo().page_size != 0) {
		exit(1);
	}

	u32	entry_val = get_value_from_entry(heap->blocks[orig_block_idx]);

	if (!entry_is_used(entry_val)) {
		exit(1);
	}

	u32		size_of_entry = entry_size(entry_val);
	const u64	original_allocation_size = size_of_entry << heap_left_shift;
	const u64	original_block_count = size_of_entry;

	const u64	requested_allocation_size = AlignPow2(new_size, getSystemInfo().page_size);
	const u32	requested_block_count = requested_allocation_size >> heap_left_shift;

	if (heap->free_blocks >= requested_block_count) {
		// Downsizing same allocation
		if (original_block_count >= requested_block_count) {
			const u32	gained_blocks = original_block_count - requested_block_count;
			heap->free_blocks += gained_blocks;
			compose_entry_value(requested_block_count, true, heap->blocks[orig_block_idx].bytes);
			// Free trailing blocks
			for (u32 i = requested_block_count; i < original_block_count; i++) {
				const u32	idx = orig_block_idx + i;
				compose_entry_value(0, false, heap->blocks[idx].bytes);
			}
			return (original);
		}
		// Upsizing allocation
		u8	*dst = heapAlloc(heap, new_size, zero);
		if (!dst) {
			exit(1);
		}
		u8	*src = original;

		const u64	cpy_size = new_size > original_allocation_size ? original_allocation_size : new_size;
		memcpy(dst, src, cpy_size);
		heapFree(heap, original);
		return (dst);
	}

	return (NULL);

	// TODO: Possible memory moving?
	// Ex: [ 0 0 1 1 0 1 0 1 0] I want to reallocate those 2 1's into 3
	// blocks, i could copy the first 1 into the first slot and then copy
	// the second 1 into the 2nd slot and then have the 3rd marked as used.
}

void	heapReset(Heap *heap)
{
	// Leaves memory commited
	memset(heap->blocks, 0, sizeof(HeapEntry) * heap->num_slots);
	heap->hint = 0;
	heap->free_blocks = heap->num_slots;
}

// Returns the actual size that was allocated for a given allocation
u64	heapGetRealAllocationSize(Heap *heap, void *ptr)
{
	const u8	*heap_mem = heap->mem;
	const u64	offset = (u8 *)ptr - heap_mem;
	const u32	orig_block_idx = offset >> heap_left_shift;

	HeapEntry	block = heap->blocks[orig_block_idx];
	return (entry_size(get_value_from_entry(block)) << heap_left_shift);
}
