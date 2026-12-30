#include "dl_core.h"

bool	dl_recompile(String8 compile_command)
{
	int status = system((char *)compile_command.str);

	return (status == 0);
}

DL_FileHandle	dl_load_file(String8 filename)
{
	DL_FileHandle	handle = {0};
	void	*result = dlopen((char *)filename.str, RTLD_NOW | RTLD_LOCAL);
	if(result == 0)
	{
		fprintf(stderr, "dlopen failed (%s): %s\n", (char *)filename.str, dlerror());
	}
	handle.u64[0] = (u64)result;
	return handle;
}

void	*dl_load_function(DL_FileHandle handle, String8 func_name)
{
	if (handle.u64[0] == 0) return NULL;
	void	*handle_ptr = (void *)handle.u64[0];
	void	*result = dlsym(handle_ptr, (char *)func_name.str);
	if (result == 0) {
		const char *dlsym_err = dlerror();
		if (dlsym_err) {
			printf("ERROR loading symbol: %s\n", dlsym_err);
		}

	}
	return result;
}

void		dl_release_file(DL_FileHandle handle)
{
	if (handle.u64[0] == 0) return;
	void	*handle_ptr = (void *)handle.u64[0];
	dlclose(handle_ptr);
}
