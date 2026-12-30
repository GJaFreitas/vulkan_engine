#ifndef BASE_CORE_H
#define BASE_CORE_H

// Heavy inspiration or straight up copy paste of macros and base functiosn
// from: https://github.com/EpicGames/raddebugger

/////////////////////
// Code base keywords

#include <stdint.h>
#undef internal
#undef global
#undef local_persist

#define internal	static
#define global		static
#define local_persist	static

#include "memfun.h"
#include "base_types.h"

#include <cglm/cglm.h>
#include <string.h>

/////////////////
// Helper Macros
#if defined(_WIN32) || defined(_WIN64)
	#ifndef OS_WINDOWS
		#define OS_WINDOWS 1
	#endif
#elif defined(__linux__)
	#ifndef OS_LINUX
		#define OS_LINUX 1
	#endif
#endif

#if defined(__GNUC__) || defined(__GNUG__)
	#ifndef COMPILER_GCC
		#define COMPILER_GCC 1
	#endif
#elif defined(__clang__)
	#ifndef COMPILER_CLANG
		#define COMPILER_CLANG 1
	#endif
#elif defined(_MSC_VER)
	#ifndef COMPILER_MSVC
		#define COMPILER_MSVC 1
	#endif
#endif

#if defined(COMPILER_GCC)
	#pragma GCC diagnostic ignored "-Woverride-init"
#elif defined(COMPILER_CLANG)
	#pragma clang diagnostic ignored "-Winitializer-overrides"
#endif

#if COMPILER_MSVC
# define AlignOf(T) __alignof(T)
#elif COMPILER_CLANG
# define AlignOf(T) __alignof(T)
#elif COMPILER_GCC
# define AlignOf(T) __alignof__(T)
#else
# error AlignOf not defined for this compiler.
#endif

#if COMPILER_MSVC || (COMPILER_CLANG && OS_WINDOWS)
# pragma section(".rdata$", read)
# define read_only __declspec(allocate(".rdata$"))
#elif (COMPILER_CLANG && OS_LINUX)
# define read_only __attribute__((section(".rodata")))
#else
# define read_only
#endif

#define Stringify_(S) #S
#define Stringify(S) Stringify_(S)

#define Glue_(A,B) A##B
#define Glue(A,B) Glue_(A,B)

#define ArrayCount(a) (sizeof(a) / sizeof((a)[0]))

#define CeilIntegerDiv(a,b) (((a) + (b) - 1)/(b))

#define Swap(T,a,b) do{T t__ = a; a = b; b = t__;}while(0)

#define Compose64Bit(a,b)  ((((u64)a) << 32) | ((u64)b))
#define Compose32Bit(a,b)  ((((u32)a) << 16) | ((u32)b))
#define Check32Bit(a,flag) (((u32)a) & ((u32)flag) == ((u32)flag))
#define AlignPow2(x,b)     (((x) + (b) - 1)&(~((b) - 1)))
#define AlignDownPow2(x,b) ((x)&(~((b) - 1)))
#define IsPow2(x)          ((x)!=0 && ((x)&((x)-1))==0)
#define IsPow2OrZero(x)    ((((x) - 1)&(x)) == 0)

#define ExtractBit(word, idx) (((word) >> (idx)) & 1)
#define Extract8(word, pos)   (((word) >> ((pos)*8))  & UINT8_MAX)
#define Extract16(word, pos)  (((word) >> ((pos)*16)) & UINT16_MAX)
#define Extract32(word, pos)  (((word) >> ((pos)*32)) & UINT32_MAX)

/////////////
// Assertions
#if COMPILER_MSVC
# define Trap() __debugbreak()
#elif COMPILER_CLANG || COMPILER_GCC
# define Trap() __builtin_trap()
#else
# error Unknown trap intrinsic for this compiler.
#endif


#define AssertAlways(x) do{if(!(x)) {Trap();}}while(0)
#if BUILD_DEBUG
# define Assert(x) AssertAlways(x)
#else
# define Assert(x) (void)(x)
#endif
#define InvalidPath        AssertAlways(!"Invalid Path!")
#define NotImplemented     AssertAlways(!"Not Implemented!")
#define NoOp               ((void)0)
#define StaticAssert(C)    static_assert(C)

#if COMPILER_MSVC
# include <intrin.h>
# if ARCH_X64
#  define ins_atomic_u128_eval_cond_assign(x,k,c) (B32)_InterlockedCompareExchange128((__int64 *)(x), ((__int64 *)&(k))[1], ((__int64 *)&(k))[0], (__int64 *)(c))
#  define ins_atomic_u64_eval(x)                  (u64)__iso_volatile_load64((__int64*)(x))
#  define ins_atomic_u64_inc_eval(x)              _InterlockedIncrement64((__int64 *)(x))
#  define ins_atomic_u64_dec_eval(x)              _InterlockedDecrement64((__int64 *)(x))
#  define ins_atomic_u64_eval_assign(x,c)         _InterlockedExchange64((__int64 *)(x), (c))
#  define ins_atomic_u64_add_eval(x,c)            _interlockedadd64((__int64 *)(x), (c))
#  define ins_atomic_u64_eval_cond_assign(x,k,c)  _InterlockedCompareExchange64((__int64 *)(x), (k), (c))
#  define ins_atomic_u32_eval(x)                  (U32)__iso_volatile_load32((__int32*)(x))
#  define ins_atomic_u32_inc_eval(x)              _InterlockedIncrement((long *)(x))
#  define ins_atomic_u32_dec_eval(x)              _InterlockedDecrement((long *)(x))
#  define ins_atomic_u32_eval_assign(x,c)         _InterlockedExchange((long *)(x), (c))
#  define ins_atomic_u32_eval_cond_assign(x,k,c)  _InterlockedCompareExchange((long *)(x), (k), (c))
#  define ins_atomic_u32_add_eval(x,c)            _interlockedadd((long *)(x), (c))
#  define ins_atomic_u8_eval_assign(x,c)          _InterlockedExchange8((char *)(x), (char)(c))
#  define ins_atomic_u8_or(x,c)                   _InterlockedOr8((char *)(x), (char)(c))
#  define ins_atomic_u32_or(x,c)                  _InterlockedOr((long *)(x), (long)(c))
# else
#  error Atomic intrinsics not defined for this compiler / architecture combination.
# endif
#elif COMPILER_CLANG || COMPILER_GCC
# include <immintrin.h>
# include <emmintrin.h>
#  define ins_atomic_u128_eval_cond_assign(x,k,c) (B32)__atomic_compare_exchange_n((__int128 *)(x),(__int128 *)(c),*(__int128 *)(k),0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST)
#  define ins_atomic_u64_eval(x)                  __atomic_load_n((u64 *)(x), __ATOMIC_SEQ_CST)
#  define ins_atomic_u64_inc_eval(x)              __atomic_add_fetch((u64 *)(x), 1, __ATOMIC_SEQ_CST)
#  define ins_atomic_u64_dec_eval(x)              __atomic_sub_fetch((u64 *)(x), 1, __ATOMIC_SEQ_CST)
#  define ins_atomic_u64_eval_assign(x,c)         __atomic_exchange_n(x, c, __ATOMIC_SEQ_CST)
#  define ins_atomic_u64_add_eval(x,c)            __atomic_add_fetch((u64 *)(x), c, __ATOMIC_SEQ_CST)
#  define ins_atomic_u64_eval_cond_assign(x,k,c)  ({ u64 _new = (c); __atomic_compare_exchange_n((u64 *)(x),&_new,(k),0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST); _new; })
#  define ins_atomic_u32_eval(x)                  __atomic_load_n(x, __ATOMIC_SEQ_CST)
#  define ins_atomic_u32_inc_eval(x)              __atomic_add_fetch((U32 *)(x), 1, __ATOMIC_SEQ_CST)
#  define ins_atomic_u32_dec_eval(x)              __atomic_sub_fetch((U32 *)(x), 1, __ATOMIC_SEQ_CST)
#  define ins_atomic_u32_add_eval(x,c)            __atomic_add_fetch((U32 *)(x), c, __ATOMIC_SEQ_CST)
#  define ins_atomic_u32_eval_assign(x,c)         __atomic_exchange_n((x), (c), __ATOMIC_SEQ_CST)
#  define ins_atomic_u32_eval_cond_assign(x,k,c)  ({ U32 _new = (c); __atomic_compare_exchange_n((U32 *)(x),&_new,(k),0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST); _new; })
#  define ins_atomic_u8_eval_assign(x,c)          __atomic_exchange_n((x), (c), __ATOMIC_SEQ_CST)
#  define ins_atomic_u8_or(x,c)                   __atomic_fetch_or((U8 *)(x), (U8)(c), __ATOMIC_SEQ_CST)
#  define ins_atomic_u32_or(x,c)                  __atomic_fetch_or((U32 *)(x), (U32)(c), __ATOMIC_SEQ_CST)
#else
#  error Atomic intrinsics not defined for this compiler / architecture.
#endif

#if COMPILER_MSVC
# define thread_static __declspec(thread)
#elif COMPILER_CLANG || COMPILER_GCC
# define thread_static __thread
#else
# error thread_static not defined for this compiler.
#endif

#if COMPILER_MSVC
# define force_inline __forceinline
#elif COMPILER_CLANG || COMPILER_GCC
# define force_inline inline __attribute__((always_inline))
#else
# error force_inline not defined for this compiler.
#endif

////////
// Units
#define KB(n)  (((u64)(n)) << 10)
#define MB(n)  (((u64)(n)) << 20)
#define GB(n)  (((u64)(n)) << 30)
#define TB(n)  (((u64)(n)) << 40)
#define Thousand(n)   ((n)*1000)
#define Million(n)    ((n)*1000000)
#define Billion(n)    ((n)*1000000000)

//////////////////////////
// Branch prediction hints
#if defined(__clang__)
# define Expect(expr, val) __builtin_expect((expr), (val))
#else
# define Expect(expr, val) (expr)
#endif

#define Likely(expr)            Expect(expr,1)
#define Unlikely(expr)          Expect(expr,0)

//////////////////
// Loop assistants

#define DeferLoop(begin, end)        for(int _i_ = ((begin), 0); !_i_; _i_ += 1, (end))

#define EachIndex(it, count) (u64 it = 0; it < (count); it += 1)
#define EachElement(it, array) (u64 it = 0; it < ArrayCount(array); it += 1)
#define EachInRange(it, range) (u64 it = (range).min; it < (range).max; it += 1)
#define EachNode(it, T, first) (T *it = first; it != 0; it = it->next)
#define EachBit(it, flags) (u64 (_i_) = (flags), it = (_i_) & -(_i_); (_i_) != 0; (_i_) &= ((_i_) - 1), it = (_i_) & -(_i_))

/////////////////
// Member Offsets

#define Member(T,m)                 (((T*)0)->m)
#define OffsetOf(T,m)               offsetof(T, m)
#define MemberFromOffset(T,ptr,off) (T)((((u8 *)ptr)+(off)))
#define MemberFromPtr(T,ptr,m)      (void*)((((u8 *)ptr)+OffsetOf(T,m)))
#define CastFromMember(T,m,ptr)     (T*)(((u8*)ptr) - OffsetOf(T,m))

////////////////////
// Memory operations

#define MemoryCopy(dst, src, size)    memmove((dst), (src), (size))
#define MemorySet(dst, byte, size)    memset((dst), (byte), (size))
#define MemoryCompare(a, b, size)     memcmp((a), (b), (size))

#define MemoryCopyStruct(d,s)  MemoryCopy((d),(s),sizeof(*(d)))
#define MemoryCopyArray(d,s)   MemoryCopy((d),(s),sizeof(d))
#define MemoryCopyTyped(d,s,c) MemoryCopy((d),(s),sizeof(*(d))*(c))
#define MemoryCopyStr8(dst, s) MemoryCopy(dst, (s).str, (s).size)

#define MemoryZero(s,z)       memset((s),0,(z))
#define MemoryZeroStruct(s)   MemoryZero((s),sizeof(*(s)))
#define MemoryZeroArray(a)    MemoryZero((a),sizeof(a))
#define MemoryZeroTyped(m,c)  MemoryZero((m),sizeof(*(m))*(c))

#define MemoryMatch(a,b,z)     (MemoryCompare((a),(b),(z)) == 0)
#define MemoryMatchStruct(a,b)  MemoryMatch((a),(b),sizeof(*(a)))
#define MemoryMatchArray(a,b)   MemoryMatch((a),(b),sizeof(a))

bool	memory_is_zero(void *ptr, u64 size);
#define MemoryIsZeroStruct(ptr) memory_is_zero((ptr), sizeof(*(ptr)))


/////////////////////////
// Clamps, mins and maxes
#define Min(A,B) (((A)<(B))?(A):(B))
#define Max(A,B) (((A)>(B))?(A):(B))
#define Clamp(A,X,B) (((X)<(A))?(A):((X)>(B))?(B):(X))
#define ClampTop(A,X) Min(A,X)
#define ClampBot(X,B) Max(X,B)

////////////////////////////
// Singly Linked List macros
#define CheckNil(nil,p) ((p) == 0 || (p) == nil)
#define SetNil(nil,p) ((p) = nil)

#define SLLQueuePush_N(f, l, n, next)			SLLQueuePush_NZ(0, f, l, n, next)
#define SLLQueuePushFront_N(f, l, n, next)		SLLQueuePushFront_NZ(0, f, l, n, next)
#define SLLQueuePop_N(f, l, next)			SLLQueuePop_NZ(0, f, l, next)

#define SLLQueuePush(f, l, n)				SLLQueuePush_NZ(0, f, l, n, next)
#define SLLQueuePushFront(f, l, n)			SLLQueuePushFront_NZ(0, f, l, n, next)
#define SLLQueuePop(f, l)				SLLQueuePop_NZ(0, f, l, next)

#define SLLStackPush_N(f,n,next) ((n)->next=(f), (f)=(n))
#define SLLStackPop_N(f,next) ((f)=(f)->next)

#define SLLStackPush(f,n) SLLStackPush_N(f,n,next)
#define SLLStackPop(f) SLLStackPop_N(f,next)


// if f == nil
// 	f = l = n
// else
// 	l->next = n
// 	l = n
#define SLLQueuePush_NZ(nil, f, l, n, next)		\
	(CheckNil(nil, f) ?				\
		(					\
			(f) = (l) = (n)			\
		)					\
	:						\
		(					\
			(l)->next = (n),		\
			(l) = (n)			\
		)					\
	)

// if f == nil
// 	f = l = n
// 	n->next = nil
// else
// 	n->next = f
// 	f = n
#define SLLQueuePushFront_NZ(nil, f, l, n, next)	\
	(CheckNil(nil, f) ?				\
		(					\
			(f) = (l) = (n)			\
		)					\
	:						\
		(					\
			(n)->next = (f),		\
			(f) = (n)			\
		)					\
	)

// if f == l
// 	f = l = nil
// else
// 	f = f->next
#define SLLQueuePop_NZ(nil, f, l, next)			\
	((f) == (l) ?					\
		(					\
			SetNil(nil, f),			\
			SetNil(nil, l)			\
		)					\
	:						\
		(					\
			(f) = (f)->next			\
		)					\
	)

//////////////////////
// Doubly linked lists

#define DLLInsert_NPZ(nil,f,l,p,n,next,prev) (CheckNil(nil,f) ? \
((f) = (l) = (n), SetNil(nil,(n)->next), SetNil(nil,(n)->prev)) :\
CheckNil(nil,p) ? \
((n)->next = (f), (f)->prev = (n), (f) = (n), SetNil(nil,(n)->prev)) :\
((p)==(l)) ? \
((l)->next = (n), (n)->prev = (l), (l) = (n), SetNil(nil, (n)->next)) :\
(((!CheckNil(nil,p) && CheckNil(nil,(p)->next)) ? (0) : ((p)->next->prev = (n))), ((n)->next = (p)->next), ((p)->next = (n)), ((n)->prev = (p))))
#define DLLPushBack_NPZ(nil,f,l,n,next,prev) DLLInsert_NPZ(nil,f,l,l,n,next,prev)
#define DLLPushFront_NPZ(nil,f,l,n,next,prev) DLLInsert_NPZ(nil,l,f,f,n,prev,next)
#define DLLRemove_NPZ(nil,f,l,n,next,prev) (((n) == (f) ? (f) = (n)->next : (0)),\
((n) == (l) ? (l) = (l)->prev : (0)),\
(CheckNil(nil,(n)->prev) ? (0) :\
((n)->prev->next = (n)->next)),\
(CheckNil(nil,(n)->next) ? (0) :\
((n)->next->prev = (n)->prev)))

// helpers
#define DLLInsert_NP(f,l,p,n,next,prev) DLLInsert_NPZ(0,f,l,p,n,next,prev)
#define DLLPushBack_NP(f,l,n,next,prev) DLLPushBack_NPZ(0,f,l,n,next,prev)
#define DLLPushFront_NP(f,l,n,next,prev) DLLPushFront_NPZ(0,f,l,n,next,prev)
#define DLLRemove_NP(f,l,n,next,prev) DLLRemove_NPZ(0,f,l,n,next,prev)
#define DLLInsert(f,l,p,n) DLLInsert_NPZ(0,f,l,p,n,next,prev)
#define DLLPushBack(f,l,n) DLLPushBack_NPZ(0,f,l,n,next,prev)
#define DLLPushFront(f,l,n) DLLPushFront_NPZ(0,f,l,n,next,prev)
#define DLLRemove(f,l,n) DLLRemove_NPZ(0,f,l,n,next,prev)


//////////////////
// Constant values
#define bitmask1   0x00000001
#define bitmask2   0x00000003
#define bitmask3   0x00000007
#define bitmask4   0x0000000f
#define bitmask5   0x0000001f
#define bitmask6   0x0000003f
#define bitmask7   0x0000007f
#define bitmask8   0x000000ff
#define bitmask9   0x000001ff
#define bitmask10  0x000003ff
#define bitmask11  0x000007ff
#define bitmask12  0x00000fff
#define bitmask13  0x00001fff
#define bitmask14  0x00003fff
#define bitmask15  0x00007fff
#define bitmask16  0x0000ffff
#define bitmask17  0x0001ffff
#define bitmask18  0x0003ffff
#define bitmask19  0x0007ffff
#define bitmask20  0x000fffff
#define bitmask21  0x001fffff
#define bitmask22  0x003fffff
#define bitmask23  0x007fffff
#define bitmask24  0x00ffffff
#define bitmask25  0x01ffffff
#define bitmask26  0x03ffffff
#define bitmask27  0x07ffffff
#define bitmask28  0x0fffffff
#define bitmask29  0x1fffffff
#define bitmask30  0x3fffffff
#define bitmask31  0x7fffffff
#define bitmask32  0xffffffff

#define bitmask33  0x00000001ffffffffull
#define bitmask34  0x00000003ffffffffull
#define bitmask35  0x00000007ffffffffull
#define bitmask36  0x0000000fffffffffull
#define bitmask37  0x0000001fffffffffull
#define bitmask38  0x0000003fffffffffull
#define bitmask39  0x0000007fffffffffull
#define bitmask40  0x000000ffffffffffull
#define bitmask41  0x000001ffffffffffull
#define bitmask42  0x000003ffffffffffull
#define bitmask43  0x000007ffffffffffull
#define bitmask44  0x00000fffffffffffull
#define bitmask45  0x00001fffffffffffull
#define bitmask46  0x00003fffffffffffull
#define bitmask47  0x00007fffffffffffull
#define bitmask48  0x0000ffffffffffffull
#define bitmask49  0x0001ffffffffffffull
#define bitmask50  0x0003ffffffffffffull
#define bitmask51  0x0007ffffffffffffull
#define bitmask52  0x000fffffffffffffull
#define bitmask53  0x001fffffffffffffull
#define bitmask54  0x003fffffffffffffull
#define bitmask55  0x007fffffffffffffull
#define bitmask56  0x00ffffffffffffffull
#define bitmask57  0x01ffffffffffffffull
#define bitmask58  0x03ffffffffffffffull
#define bitmask59  0x07ffffffffffffffull
#define bitmask60  0x0fffffffffffffffull
#define bitmask61  0x1fffffffffffffffull
#define bitmask62  0x3fffffffffffffffull
#define bitmask63  0x7fffffffffffffffull
#define bitmask64  0xffffffffffffffffull

#define bit1   (1<<0)
#define bit2   (1<<1)
#define bit3   (1<<2)
#define bit4   (1<<3)
#define bit5   (1<<4)
#define bit6   (1<<5)
#define bit7   (1<<6)
#define bit8   (1<<7)
#define bit9   (1<<8)
#define bit10  (1<<9)
#define bit11  (1<<10)
#define bit12  (1<<11)
#define bit13  (1<<12)
#define bit14  (1<<13)
#define bit15  (1<<14)
#define bit16  (1<<15)
#define bit17  (1<<16)
#define bit18  (1<<17)
#define bit19  (1<<18)
#define bit20  (1<<19)
#define bit21  (1<<20)
#define bit22  (1<<21)
#define bit23  (1<<22)
#define bit24  (1<<23)
#define bit25  (1<<24)
#define bit26  (1<<25)
#define bit27  (1<<26)
#define bit28  (1<<27)
#define bit29  (1<<28)
#define bit30  (1<<29)
#define bit31  (1<<30)
#define bit32  (1<<31)

#define bit33  (1ull<<32)
#define bit34  (1ull<<33)
#define bit35  (1ull<<34)
#define bit36  (1ull<<35)
#define bit37  (1ull<<36)
#define bit38  (1ull<<37)
#define bit39  (1ull<<38)
#define bit40  (1ull<<39)
#define bit41  (1ull<<40)
#define bit42  (1ull<<41)
#define bit43  (1ull<<42)
#define bit44  (1ull<<43)
#define bit45  (1ull<<44)
#define bit46  (1ull<<45)
#define bit47  (1ull<<46)
#define bit48  (1ull<<47)
#define bit49  (1ull<<48)
#define bit50  (1ull<<49)
#define bit51  (1ull<<50)
#define bit52  (1ull<<51)
#define bit53  (1ull<<52)
#define bit54  (1ull<<53)
#define bit55  (1ull<<54)
#define bit56  (1ull<<55)
#define bit57  (1ull<<56)
#define bit58  (1ull<<57)
#define bit59  (1ull<<58)
#define bit60  (1ull<<59)
#define bit61  (1ull<<60)
#define bit62  (1ull<<61)
#define bit63  (1ull<<62)
#define bit64  (1ull<<63)

///////////////////
// Helper functions

DenseTime	dense_time_from_date_time(DateTime date_time);

/////////////////////
// OS Specific things

typedef struct
{
	u64	page_size;
	u32	core_count;
}	SystemInfo;
SystemInfo	getSystemInfo(void);

////////////////////
// Memory operations

void	*reserve_memory(u64 size);
bool	commit_memory(void *ptr, u64 size);
void	decommit_memory(void *ptr, u64 size);
void	release_memory(void *ptr, u64 size);

// Printing to stdout
void	print(const char *fmt, ...);

//////////
// Timings

u64	get_ms(void);

///////////////////////////
// Entry point to real main
#include "base_thread.h"
void	main_thread_base_entry_point(int argc, char **argv);
void	entry_point(int argc, char **argv);
void	supplement_thread_entry_point(void (*_entry_point)(void *), void *ptr);
Thread	thread_launch(ThreadEntryPointFunctionType *f, void *p);
bool	thread_join(Thread thread);

////////
// Casts

u16	safe_cast_u16(u32 x);
u32	safe_cast_u32(u64 x);
i32	safe_cast_s32(i64 x);

#endif // !BASE_CORE_H
