#include "base_file.h"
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
	File	file = file_open(AccessFlags_Read, path);
	bool result = file_write(file, rng_1u64(0, data.size), data.str) == data.size;
	file_close(file);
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
