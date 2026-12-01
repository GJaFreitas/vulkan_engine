#ifndef BASE_THREAD_H
#define BASE_THREAD_H

#include "base_types.h"

typedef struct Thread
{
	u64	u64[1];
}	Thread;
typedef void ThreadEntryPointFunctionType(void *p);

typedef struct Mutex
{
	u64	u64[1];
}	Mutex;

typedef struct RWMutex
{
	u64	u64[1];
}	RWMutex;

typedef struct CondVar
{
	u64	u64[1];
}	CondVar;

typedef struct Barrier
{
	u64	u64[1];
}	Barrier;

///////////
// Barriers

Barrier	barrier_alloc(u64 count);
void	barrier_release(Barrier barrier);
void	barrier_wait(Barrier barrier);


#endif // !BASE_THREAD_H
