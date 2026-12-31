#ifndef BASE_FILE_INC_H 
#define BASE_FILE_INC_H 

#include "base_types.h"
#include "base_str.h"
#include "base_core.h"
#include <stdlib.h>
#include <limits.h>
#include <sys/types.h>
#include <dirent.h>

#define PATH_MAX	4096

typedef u32	FileIterFlags;
enum
{
	FileIterFlag_SkipFolders = (1 << 0),
	FileIterFlag_SkipFiles = (1 << 1),
	FileIterFlag_SkipHiddenFiles = (1 << 2),
	FileIterFlag_Don = (1 << 3)
};

typedef struct FileIter
{
	FileIterFlags	flags;
	// NOTE: This is more than needed for windows.h but less than the next
	// power of 2 to not waste space
	u8		mem[800];
}	FileIter;

typedef u32	AccessFlags;
enum {
	AccessFlags_Read = (1 << 0),
	AccessFlags_Write = (1 << 1),
	AccessFlags_Append = (1 << 2),
	AccessFlags_CreateNew = (1 << 3), // Fails if file exists
};

typedef u32 FilePropertyFlags;
enum
{
	FilePropertyFlag_IsFolder = (1 << 0),
};

typedef struct FileProperties
{
	FilePropertyFlags	flags;
	u64			size;
	DenseTime		modified;
	DenseTime		created;
}	FileProperties;

typedef struct FileInfo
{
	String8		name;
	FileProperties	props;
}	FileInfo;

typedef struct File	File;
struct File
{
	u64	u64[1];
};

///////////////
// File helpers

File	file_zero(void);
bool	file_match(File a, File b);

/////////////////////
// Filesystem Helpers

String8		data_from_file_path(Arena *arena, String8 path);
bool		write_data_to_file_path(String8 path, String8 data);
bool		write_data_list_to_file_path(String8 path, String8List list);
bool		append_data_to_file_path(String8 path, String8 data);
String8		string_from_file_range(Arena *arena, File file, Rng1U64 range);
String8		file_read_cstring(Arena *arena, File file, u64 off);

void		file_start_watch(String8 path);
void		file_stop_watch(String8 path);
bool		file_was_modified(String8 path);

///////////////////
// Filesystem funcs

File           file_open(AccessFlags flags, String8 path);
File           file_open_stdout(void);
void           file_close(File file);
u64            file_read(File file, Rng1U64 rng, void *out_data);
#define file_read_struct(f, off, ptr) file_read((f), r1u64((off), (off)+sizeof(*(ptr))), (ptr))
u64            file_write(File file, Rng1U64 rng, void *data);
FileProperties file_properties_from_file(File handle);
FileProperties file_properties_from_file_path(String8 path);
bool           file_flush(File file);
bool           delete_file_at_path(String8 path);
String8        full_path_from_path(Arena *arena, String8 path);
bool           file_path_exists(String8 path);
bool           folder_path_exists(String8 path);

// directory iteration
FileIter *file_iter_begin(Arena *arena, String8 path, FileIterFlags flags);
bool file_iter_next(Arena *arena, FileIter *iter, FileInfo *info_out);
void file_iter_end(FileIter *iter);

// directory creation
bool make_directory(String8 path);

#endif // !BASE_FILE_INC_H
