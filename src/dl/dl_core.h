#ifndef DL_CORE_H
#define DL_CORE_H

#include "base_core.h"
#include "base_str.h"

#include <dlfcn.h>

typedef struct DL_FileHandle	DL_FileHandle;
struct DL_FileHandle
{
	u64	u64[1];
};

bool		dl_recompile(String8 compile_command);
DL_FileHandle	dl_load_file(String8 filename);
void		dl_release_file(DL_FileHandle handle);
void		*dl_load_function(DL_FileHandle handle, String8 func_name);

#endif // !DL_CORE_H
