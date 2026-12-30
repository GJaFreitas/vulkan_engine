#include "linux_base.h"
#include "base_arena.h"
#include "base_core.h"
#include "base_math.h"
#include "base_str.h"
#include "base_thread.h"
#include "base_thread_ctx.h"
#include "base_types.h"
#include <asm-generic/errno.h>
#include <bits/pthreadtypes.h>
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

int	main(int argc, char **argv)
{
	// Set up OS-layer
	{
		// Get system info
		{
			SystemInfo	*sys_info = &lnx_state.system_info;

			sys_info->core_count = get_nprocs();
			sys_info->page_size = sysconf(_SC_PAGESIZE);
		}


		// Main thread ctx
		TCTX	*main_tctx = tctx_alloc();
		tctx_select(main_tctx);

		// Linux state
		lnx_state.arena = arena_alloc();
		lnx_state.entity_arena = arena_alloc();
		pthread_mutex_init(&lnx_state.entity_mutex, 0);
	}

	// Entry point for actual code
	main_thread_base_entry_point(argc, argv);

	return 0;
}

SystemInfo	getSystemInfo(void)
{
	return lnx_state.system_info;
}

/////////
// Memory

void	*reserve_memory(u64 size)
{
	void *result = mmap(0, size, PROT_NONE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
	if(result == MAP_FAILED)
	{
		result = 0;
	}
	return result;
}

bool	commit_memory(void *ptr, u64 size)
{
	return mprotect(ptr, size, PROT_READ|PROT_WRITE) == 0;
}

void	decommit_memory(void *ptr, u64 size)
{
	madvise(ptr, size, MADV_DONTNEED);
	mprotect(ptr, size, PROT_NONE);
}

void	release_memory(void *ptr, u64 size)
{
	munmap(ptr, size);
}

///////////////////
// Helper functions

u64	get_ms(void)
{
	struct timespec ts = {0};
	clock_gettime(CLOCK_MONOTONIC, &ts);
	u64 result = (u64)ts.tv_sec * 1000000ull + (u64)ts.tv_nsec / 1000ull;
	return result;
}

DateTime	lnx_date_time_from_tm(tm in, u32 msec)
{
	DateTime dt = {0};
	dt.sec  = in.tm_sec;
	dt.min  = in.tm_min;
	dt.hour = in.tm_hour;
	dt.day  = in.tm_mday-1;
	dt.month  = in.tm_mon;
	dt.year = in.tm_year+1900;
	dt.ms = msec;
	return dt;
}

tm	lnx_tm_from_date_time(DateTime dt)
{
	tm result = {0};
	result.tm_sec = dt.sec;
	result.tm_min = dt.min;
	result.tm_hour= dt.hour;
	result.tm_mday= dt.day+1;
	result.tm_mon = dt.month;
	result.tm_year= dt.year-1900;
	return result;
}

DenseTime	lnx_dense_time_from_timespec(timespec in)
{
	DenseTime result = 0;
	{
		struct tm tm_time = {0};
		gmtime_r(&in.tv_sec, &tm_time);
		DateTime date_time = lnx_date_time_from_tm(tm_time, in.tv_nsec/Million(1));
		result = dense_time_from_date_time(date_time);
	}
	return result;
}

FileProperties	lnx_file_properties_from_stat(struct stat *s)
{
	FileProperties props = {0};
	props.size     = s->st_size;
	props.created  = lnx_dense_time_from_timespec(s->st_ctim);
	props.modified = lnx_dense_time_from_timespec(s->st_mtim);
	if(s->st_mode & S_IFDIR)
	{
		props.flags |= FilePropertyFlag_IsFolder;
	}
	return props;
}

///////////////////
// Filesystem funcs

File	file_open(AccessFlags flags, String8 path)
{
	int	open_flags = 0;

	if (flags & AccessFlags_Write && flags & AccessFlags_Read)
		open_flags = O_RDWR;
	if (flags & AccessFlags_Write)
		open_flags = O_WRONLY;
	if (flags & AccessFlags_Read)
		open_flags = O_RDONLY;

	if (flags & AccessFlags_Append) {
		open_flags |= O_APPEND;
	} else if (flags & AccessFlags_Write) {
		open_flags |= O_TRUNC;
	}

	if (flags & (AccessFlags_Write|AccessFlags_Append)) {
		open_flags |= O_CREAT;
	}

	if (flags & AccessFlags_CreateNew) {
		open_flags |= O_CREAT | O_EXCL;
	}

	Temp	scratch = scratch_begin(0, 0);

	String8	path_copy = push_str8_copy(scratch.arena, path);
	int	fd = open((char *)path_copy.str, open_flags);
	File	handle = {0};
	if (fd != -1) {
		handle.u64[0] = fd;
	}

	scratch_end(scratch);
	return handle;
}

void	file_close(File handle)
{
	if (file_match(handle, file_zero())) return;
	int	fd = (int)handle.u64[0];
	close(fd);
}

u64	file_write(File handle, Rng1U64 rng, void *data)
{
	if (file_match(handle, file_zero())) return 0;
	int	fd = (int)handle.u64[0];
	u64	total_bytes_to_write = dim_1u64(rng);
	u64	total_bytes_writen = 0;
	u64	total_bytes_left_to_write = total_bytes_to_write;
	for (;total_bytes_left_to_write > 0;) {
		i64	write_result = pwrite(fd, data, total_bytes_left_to_write, total_bytes_writen + rng.min);
		if (write_result >= 0) {
			total_bytes_left_to_write -= write_result;
			total_bytes_writen += write_result;
		} else {
			break;
		}
	}
	return total_bytes_writen;
}

u64	file_read(File handle, Rng1U64 rng, void *out_data)
{
	if (file_match(handle, file_zero())) return 0;
	int	fd = (int)handle.u64[0];
	u64	total_bytes_to_read = dim_1u64(rng);
	u64	total_bytes_read = 0;
	u64	total_bytes_left_to_read = total_bytes_to_read;
	for (;total_bytes_left_to_read > 0;) {
		i64	read_result = pread(fd, out_data, total_bytes_left_to_read, total_bytes_read + rng.min);
		if (read_result >= 0) {
			total_bytes_left_to_read -= read_result;
			total_bytes_read += read_result;
		} else {
			break;
		}
	}
	return total_bytes_read;
}

FileProperties	file_properties_from_file(File handle)
{
	int	fd = (int)handle.u64[0];
	struct stat	f_stat = {0};
	int	stat_result = fstat(fd, &f_stat);
	FileProperties props = {0};
	if (stat_result != -1) {
		props = lnx_file_properties_from_stat(&f_stat);
	}
	return props;
}

FileProperties	file_properties_from_file_path(String8 path)
{
	Temp scratch = scratch_begin(0, 0);
	String8 path_copy = str8_copy(scratch.arena, path);
	struct stat f_stat = {0};
	int stat_result = stat((char *)path_copy.str, &f_stat);
	FileProperties props = {0};
	if(stat_result != -1)
	{
		props = lnx_file_properties_from_stat(&f_stat);
	}
	scratch_end(scratch);
	return props;
}

bool            file_flush(File handle)
{
	int	fd = (int)handle.u64[0];
	bool	result = fsync(fd) == 0;
	return result;
}

bool            delete_file_at_path(String8 path)
{
	Temp scratch = scratch_begin(0, 0);
	bool result = 0;
	String8 path_copy = push_str8_copy(scratch.arena, path);
	if(remove((char *)path_copy.str) != -1)
	{
		result = 1;
	}
	scratch_end(scratch);
	return result;

}

String8	full_path_from_path(Arena *arena, String8 path)
{
	Temp scratch = scratch_begin(&arena, 1);
	String8 path_copy = str8_copy(scratch.arena, path);
	char buffer[PATH_MAX] = {0};
	realpath((char *)path_copy.str, buffer);
	String8 result = str8_copy(arena, str8_cstring(buffer));
	scratch_end(scratch);
	return result;
}

bool	file_path_exists(String8 path)
{
	Temp scratch = scratch_begin(0, 0);
	String8 path_copy = push_str8_copy(scratch.arena, path);
	scratch_end(scratch);
	int access_result = access((char *)path_copy.str, F_OK);
	bool result = 0;
	if(access_result == 0)
	{
		result = 1;
	}
	return result;
}

bool	folder_path_exists(String8 path)
{
	Temp scratch = scratch_begin(0, 0);
	bool exists = 0;
	String8  path_copy = str8_copy(scratch.arena, path);
	DIR *handle = opendir((char *)path_copy.str);
	if(handle)
	{
		closedir(handle);
		exists = 1;
	}
	scratch_end(scratch);
	return exists;
}

// directory iteration

FileIter	*file_iter_begin(Arena *arena, String8 path, FileIterFlags flags)
{
	FileIter	*base_it = push_array(arena, FileIter, 1);
	base_it->flags = flags;
	LNX_FileIter	*it = (LNX_FileIter *)base_it->mem;
	String8	path_copy = str8_copy(arena, path);
	it->dir = opendir((char *)path_copy.str);
	it->path = path_copy;
	return base_it;
}

bool	file_iter_next(Arena *arena, FileIter *iter, FileInfo *info_out)
{
	bool	result = false;
	LNX_FileIter	*it = (LNX_FileIter *)iter->mem;
	for (;it->dir != 0;) {
		// Next entry
		it->dp = readdir(it->dir);
		result = it->dp != 0;

		struct stat	st = {0};
		int stat_result = 0;
		if (result) {
			Temp scratch = scratch_begin(&arena, 1);
			String8	full_path = str8f(scratch.arena, "%S/%s", it->path, it->dp->d_name);
			stat_result = stat((char *)full_path.str, &st);
			scratch_end(scratch);
		}

		// Determine filters from flags
		bool	filtered = false;
		if (result) {
			filtered = ((st.st_mode == S_IFDIR && iter->flags & FileIterFlag_SkipFolders) ||
				(st.st_mode == S_IFREG && iter->flags & FileIterFlag_SkipFiles) ||
				(it->dp->d_name[0] == '.' && it->dp->d_name[1] == 0) ||
				(it->dp->d_name[0] == '.' && it->dp->d_name[1] == '.' && it->dp->d_name[2] == 0));
		}

		if (result && !filtered) {
			info_out->name = str8_copy(arena, str8_cstring(it->dp->d_name));
			if (stat_result != -1) {
				info_out->props = lnx_file_properties_from_stat(&st);
			}
			break;
		}

		if (!result) break;
	}
	return result;
}

void	file_iter_end(FileIter *iter)
{
	LNX_FileIter *lnx_iter = (LNX_FileIter *)iter->mem;
	closedir(lnx_iter->dir);
}


bool make_directory(String8 path)
{
	Temp scratch = scratch_begin(0, 0);
	bool result = 0;
	String8 path_copy = push_str8_copy(scratch.arena, path);
	if(mkdir((char *)path_copy.str, 0755) != -1)
	{
		result = 1;
	}
	else
{
		// match windows behavior
		result = file_path_exists(path);
	}
	scratch_end(scratch);
	return result;
}

File	file_open_stdout(void)
{
	File	handle = {{STDOUT_FILENO}};
	return handle;
}

///////////////////////////////////////////
// Linux entities (Every sync mechanism) 

LNX_Entity	*lnx_entity_alloc(LNX_EntityKind kind)
{
	LNX_Entity	*entity = 0;
	DeferLoop(pthread_mutex_lock(&lnx_state.entity_mutex),
	   pthread_mutex_unlock(&lnx_state.entity_mutex))
	{
		entity = lnx_state.entity_free;
		// There is at least one free entity
		if (entity) {
			SLLStackPop(lnx_state.entity_free);
		} else {
			entity = push_array_no_zero(lnx_state.entity_arena, LNX_Entity, 1);
		}
	}
	MemoryZeroStruct(entity);
	entity->kind = kind;
	return entity;
}

void	lnx_entity_release(LNX_Entity *entity)
{
	DeferLoop(pthread_mutex_lock(&lnx_state.entity_mutex),
	   pthread_mutex_unlock(&lnx_state.entity_mutex))
	{
		SLLStackPush(lnx_state.entity_free, entity);
	}
}


//////////////////////////////////////////
// Threads, barriers and other such things

void	*lnx_thread_entry_point(void *p)
{
	LNX_Entity	*e = p;
	supplement_thread_entry_point(e->thread.func, e->thread.ptr);
	return 0;
}

bool	thread_join(Thread thread)
{
	if (MemoryIsZeroStruct(&thread)) return false;
	LNX_Entity	*entity = (LNX_Entity *)thread.u64[0];
	int	join_result = pthread_join(entity->thread.handle, 0);
	lnx_entity_release(entity);
	return join_result == 0;
}

Thread	thread_launch(void (*f)(void *), void *p)
{
	LNX_Entity	*entity = lnx_entity_alloc(LNX_EntityKind_Thread);
	entity->thread.func = f;
	entity->thread.ptr = p;
	int pthread_result = pthread_create(&entity->thread.handle, 0, lnx_thread_entry_point, entity);
	if (pthread_result == -1) {
		lnx_entity_release(entity);
	}
	Thread	handle = {{0}};
	handle.u64[0] = entity->thread.handle;
	return handle;
}

Barrier barrier_alloc(u64 count)
{
	LNX_Entity	*entity = lnx_entity_alloc(LNX_EntityKind_Barrier);
	if (entity) {
		pthread_barrier_init(&entity->barrier, NULL, count);
	}
	Barrier	result = {{(u64)entity}};
	return result;
}

void barrier_release(Barrier barrier)
{
	LNX_Entity *entity = (LNX_Entity*)barrier.u64[0];
	if(entity) {
		pthread_barrier_destroy(&entity->barrier);
		lnx_entity_release(entity);
	}
}

void barrier_wait(Barrier barrier)
{
	LNX_Entity	*entity = (LNX_Entity*)barrier.u64[0];
	if (entity) {
		pthread_barrier_wait(&entity->barrier);
	}
}

//////////
// Mutexes

Mutex	mutex_alloc(void)
{
	LNX_Entity	*entity = lnx_entity_alloc(LNX_EntityKind_ConditionVariable);
	int init_result = pthread_mutex_init(&entity->mutex_handle, 0);
	if (init_result == -1) {
		lnx_entity_release(entity);
		entity = 0;
	}
	Mutex handle = {{(u64)entity}};
	return handle;
}

void	mutex_release(Mutex mutex)
{
	if (MemoryIsZeroStruct(&mutex)) return ;
	LNX_Entity	*entity = (LNX_Entity*)mutex.u64[0];
	pthread_mutex_destroy(&entity->mutex_handle);
	lnx_entity_release(entity);
}

void	mutex_take(Mutex mutex)
{
	if (MemoryIsZeroStruct(&mutex)) return ;
	LNX_Entity	*entity = (LNX_Entity*)mutex.u64[0];
	pthread_mutex_lock(&entity->mutex_handle);
}

void	mutex_drop(Mutex mutex)
{
	if (MemoryIsZeroStruct(&mutex)) return ;
	LNX_Entity	*entity = (LNX_Entity*)mutex.u64[0];
	pthread_mutex_unlock(&entity->mutex_handle);
}

///////////////////
// Conditional vars

CondVar	cond_var_alloc(void)
{
	LNX_Entity	*entity = lnx_entity_alloc(LNX_EntityKind_ConditionVariable);
	pthread_condattr_t	cond_attr;
	pthread_condattr_init(&cond_attr);
	pthread_condattr_setclock(&cond_attr, CLOCK_MONOTONIC);
	int init_result = pthread_cond_init(&entity->cv.cond_handle, &cond_attr);
	pthread_condattr_destroy(&cond_attr);
	if (init_result == -1) {
		lnx_entity_release(entity);
		entity = 0;
	}
	int init_result2 = pthread_mutex_init(&entity->cv.rwlock_mutex_handle, NULL);
	if (init_result2 == -1) {
		pthread_cond_destroy(&entity->cv.cond_handle);
		lnx_entity_release(entity);
		entity = 0;
	}
	CondVar	handle = {{(u64)entity}};
	return handle;
}

void	cond_var_release(CondVar cv)
{
	if (MemoryIsZeroStruct(&cv)) return ;
	LNX_Entity	*entity = (LNX_Entity*)cv.u64[0];
	pthread_cond_destroy(&entity->cv.cond_handle);
	pthread_mutex_destroy(&entity->cv.rwlock_mutex_handle);
	lnx_entity_release(entity);
}

bool	cond_var_wait(CondVar cv, Mutex mtx, u64 endt_us)
{
	if (MemoryIsZeroStruct(&cv)) return 0;
	if (MemoryIsZeroStruct(&mtx)) return 0;
	LNX_Entity	*cv_ent = (LNX_Entity*)cv.u64[0];
	LNX_Entity	*mtx_ent = (LNX_Entity*)mtx.u64[0];
	struct timespec endt_timespec;
	endt_timespec.tv_sec = endt_us/Million(1);
	endt_timespec.tv_nsec = Thousand(1) * (endt_us - (endt_us/Million(1))*Million(1));
	int	wait_result = pthread_cond_timedwait(&cv_ent->cv.cond_handle, &mtx_ent->mutex_handle, &endt_timespec);
	return (wait_result != ETIMEDOUT);
}

void	cond_var_signal(CondVar cv)
{
	if (MemoryIsZeroStruct(&cv)) return ;
	LNX_Entity	*entity = (LNX_Entity*)cv.u64[0];
	pthread_cond_signal(&entity->cv.cond_handle);
}

void	cond_var_broadcast(CondVar cv)
{
	if (MemoryIsZeroStruct(&cv)) return ;
	LNX_Entity	*entity = (LNX_Entity*)cv.u64[0];
	pthread_cond_broadcast(&entity->cv.cond_handle);
}

//////
// CWD

void	get_cwd(char **cwd, u32 *cwd_size_ptr)
{
	*cwd = getcwd(NULL, 0);
	*cwd_size_ptr = cstring8_length(*cwd);
}

// Print

void	print(const char *fmt, ...)
{
	Temp	scratch = scratch_begin(0, 0);
	va_list	args;
	va_start(args, fmt);
	String8 str = str8fv(scratch.arena, fmt, args);
	write(STDOUT_FILENO, str.str, str.size);
	va_end(args);
	scratch_end(scratch);
}
