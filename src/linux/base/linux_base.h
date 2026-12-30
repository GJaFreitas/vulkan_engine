#ifndef LINUX_BASE_H
#define LINUX_BASE_H

#include "base_arena.h"
#include "base_core.h"
#include "base_thread_ctx.h"
#include "base_file.h"
#include "base_str.h"
#include "base_types.h"
#include "base_thread.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/sysinfo.h>
#include <sys/stat.h>

#include <errno.h>
#define LNX_RETRY_ON_EINTR(expr) \
do {                           \
	ssize_t _lnx_rc;             \
	do {                         \
		_lnx_rc = (expr);          \
	} while(_lnx_rc < 0 && errno == EINTR); \
} while(0)

typedef struct timespec	timespec;
typedef struct tm	tm;

typedef enum LNX_EntityKind
{
	LNX_EntityKind_Thread,
	LNX_EntityKind_Mutex,
	LNX_EntityKind_RWMutex,
	LNX_EntityKind_ConditionVariable,
	LNX_EntityKind_Barrier,
}	LNX_EntityKind;

typedef struct LNX_Entity	LNX_Entity;
struct LNX_Entity
{
	LNX_Entity *next;
	LNX_EntityKind kind;
	union
	{
		struct thread
		{
			pthread_t handle;
			ThreadEntryPointFunctionType *func;
			void *ptr;
		} thread;
		pthread_mutex_t mutex_handle;
		pthread_rwlock_t rwmutex_handle;
		struct cv
		{
			pthread_cond_t cond_handle;
			pthread_mutex_t rwlock_mutex_handle;
		} cv;
		pthread_barrier_t barrier;
	};
};

typedef struct LNX_State
{
	Arena		*arena;
	SystemInfo	system_info;
	pthread_mutex_t	entity_mutex;
	Arena		*entity_arena;
	LNX_Entity	*entity_free;
}
LNX_State;
global LNX_State	lnx_state = {0};

typedef struct LNX_FileIter
{
	DIR		*dir;
	struct dirent	*dp;
	String8		path;
}
LNX_FileIter;
StaticAssert(sizeof(Member(FileIter, mem)) >= sizeof(LNX_FileIter));

#endif // !LINUX_BASE_H
