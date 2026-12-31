#include "base_file.h"
#include "base_thread_ctx.h"
#include "base_core.h"
#include "base_math.h"

///////////////
// File helpers

File	file_zero(void)
{
	File	file = {0};
	return file;
}

bool	file_match(File a, File b)
{
	bool	result = MemoryMatchStruct(&a, &b);
	return result;
}

/////////////////////
// Filesystem Helpers

typedef struct
{
	String8 path;
	u64	timestamp;
}	FileWatchEntry;

internal Arena		*file_watch_arena = 0;
internal FileWatchEntry	*file_watch_table = 0;
internal const u32	file_watch_table_size = 128;
internal u32		file_watch_count = 0;

internal i32	file_index(String8 path)
{
	for (u32 i = 0; i < file_watch_count; i++) {
		if (str8_match(path, file_watch_table[i].path, 0)) {
			return i;
		}
	}
	return -1;
}

void		file_start_watch(String8 path)
{
	Assert(path.str);
	if (file_watch_arena == 0) {
		file_watch_arena = arena_alloc();
		file_watch_table = push_array(file_watch_arena, FileWatchEntry, file_watch_table_size);
	}
	if (file_index(path) == -1) {
		if (file_watch_count >= file_watch_table_size) {
			fprintf(stderr, "No space for new file watch.\n");
			return;
		}
		file_watch_table[file_watch_count].path = str8_copy(file_watch_arena, path);
		file_watch_table[file_watch_count].timestamp = file_properties_from_file_path(path).modified;
		file_watch_count++;
	}
}

void		file_stop_watch(String8 path) 
{
	Assert(path.str);
	i32	i = file_index(path);
	if (i != -1) {
		if (file_watch_count == 1) {
			file_watch_table[i] = (FileWatchEntry){0};
			file_watch_count--;
			return;
		}
		file_watch_table[i] = file_watch_table[file_watch_count - 1];
		file_watch_count--;
	}
}

bool		file_was_modified(String8 path)
{
	Assert(path.str);
	i32	i = file_index(path);
	if (i != -1) {
		const u64	cur_timestamp = file_properties_from_file_path(file_watch_table[i].path).modified;
		// Atomic save guard (editor deleting/renaming file as its polled)
		if (cur_timestamp == 0) return false;
		if (cur_timestamp != file_watch_table[i].timestamp) {
			file_watch_table[i].timestamp = cur_timestamp;
			return true;
		} else {
			return false;
		}
	}
	return false;
}

String8		data_from_file_path(Arena *arena, String8 path)
{
	File	file = file_open(AccessFlags_Read, path);
	FileProperties	props = file_properties_from_file(file);
	String8	data = string_from_file_range(arena, file, rng_1u64(0, props.size));
	file_close(file);
	return data;
}

bool		write_data_to_file_path(String8 path, String8 data)
{
	File	file = file_open(AccessFlags_Write, path);
	if (file_match(file, file_zero())) return false;
	bool result = (file_write(file, rng_1u64(0, data.size), data.str) == data.size);
	file_close(file);
	return result;
}

bool		write_data_list_to_file_path(String8 path, String8List list)
{
	File	file = file_open(AccessFlags_Write, path);
	if (file_match(file, file_zero())) return false;
	Temp	scratch = scratch_begin(0, 0);
	u64	write_buf_size = KB(64);
	u8	*write_buf = push_array_no_zero(scratch.arena, u8, write_buf_size);
	u64	write_buf_used = 0;
	u64	file_offset = 0;
	String8Node	*string_node = list.first;
	u64	cur_string_offset = 0;
	for (;file_offset < list.combined_size;) {
		// Fill write buffer
		for (;string_node != 0;) {
			u64	bytes_to_copy = string_node->string.size - cur_string_offset;
			bytes_to_copy = Min(bytes_to_copy, write_buf_size - write_buf_used);
			MemoryCopy(write_buf + write_buf_used, string_node->string.str + cur_string_offset, bytes_to_copy);
			cur_string_offset += bytes_to_copy;
			write_buf_used += bytes_to_copy;
			// Did we copy the whole string? If not then break and we keep copying from this string
			if (cur_string_offset < string_node->string.size) break;
			// If yes then reset the string offset and start copying from the next one
			cur_string_offset = 0;
			string_node = string_node->next;
		}
		u64 written_bytes = file_write(file, rng_1u64(file_offset, file_offset + write_buf_used), write_buf);
		file_offset += written_bytes;
		if (written_bytes != write_buf_used) break;
		write_buf_used = 0;
	}
	bool result = (file_offset == list.combined_size);
	file_close(file);
	scratch_end(scratch);
	return result;
}

String8		string_from_file_range(Arena *arena, File file, Rng1U64 range)
{
	u64 pre_pos = arena_pos(arena);
	String8 result;
	result.size = dim_1u64(range);
	result.str = push_array_no_zero(arena, u8, result.size);
	u64 actual_read_size = file_read(file, range, result.str);
	if(actual_read_size < result.size)
	{
		arena_pop_to(arena, pre_pos + actual_read_size);
		result.size = actual_read_size;
	}
	return result;
}
