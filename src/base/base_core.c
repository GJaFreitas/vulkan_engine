#include <stdint.h>
#define MEM_IMPLEMENTATION
#include "memfun.h"

#include "base_str.h"
#include "base_core.h"

#define STB_SPRINTF_IMPLEMENTATION
#include "stb_sprintf.h"

///////////////////
// Helper functions

DenseTime	dense_time_from_date_time(DateTime date_time)
{
	DenseTime result = 0;
	result += date_time.year;
	result *= 12;
	result += date_time.month;
	result *= 31;
	result += date_time.day;
	result *= 24;
	result += date_time.hour;
	result *= 60;
	result += date_time.min;
	result *= 61;
	result += date_time.sec;
	result *= 1000;
	result += date_time.ms;
	return(result);
}

bool	memory_is_zero(void *ptr, u64 size)
{
	bool	result = true;
	// Size in chunks of 8
	u64	count8 = (size >> 3);
	// Rest of div by 8
	u64	extra = (size & 0x7);
	u64	*ptr64 = (u64*)ptr;
	for (u64 i = 0; i < count8; i++, ptr64++) {
		if (*ptr64) {
			result = 0;
			goto done;
		}
	}
	u8	*ptr8 = (u8*)ptr64;
	for (u64 i = 0; i < extra; i++, ptr8++) {
		if (*ptr8) {
			result = 0;
			goto done;
		}
	}
done:
	return result;
}

////////
// Casts

u16	safe_cast_u16(u32 x)
{
  AssertAlways(x <= UINT16_MAX);
  u16 result = (u16)x;
  return result;
}

u32	safe_cast_u32(u64 x)
{
  AssertAlways(x <= UINT32_MAX);
  u32 result = (u32)x;
  return result;
}

i32	safe_cast_s32(i64 x)
{
  AssertAlways(x <= INT32_MAX);
  i32 result = (i32)x;
  return result;
}
