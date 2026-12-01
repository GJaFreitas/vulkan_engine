#ifndef BASE_TYPES_H
#define BASE_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <cglm/cglm.h>

typedef int8_t		i8;
typedef int16_t		i16;
typedef int32_t		i32;
typedef int64_t		i64;

typedef uint8_t		u8;
typedef uint16_t	u16;
typedef uint32_t	u32;
typedef uint64_t	u64;

typedef float		float32;
typedef float		real32;

typedef float		f32;
typedef double		f64;

typedef double		float64;
typedef double		real64;

typedef float		float2[2];
typedef float		float3[3];
typedef float		float4[4];
typedef float4		float4x4[4];


typedef int		int2[2];
typedef int		int3[3];
typedef int		int4[4];

typedef u32		uint;
typedef uint		uint2[2];
typedef uint		uint3[3];
typedef uint		uint4[4];

///////////////
// Vector types

typedef union Vec2F32 Vec2F32;
union Vec2F32
{
	struct
	{
		f32 x;
		f32 y;
	};
	vec2	cglm;
	f32	v[2];
};

typedef union Vec3F32 Vec3F32;
union Vec3F32
{
	struct
	{
		f32 x;
		f32 y;
		f32 z;
	};
	vec3	cglm;
	f32	v[3];
};

typedef union Vec4F32 Vec4F32;
union Vec4F32
{
	struct
	{
		f32 x;
		f32 y;
		f32 z;
		f32 w;
	};
	vec4	cglm;
	f32	v[4];
};

/////////
// Ranges

typedef union Rng1u8 Rng1u8;
union Rng1U8
{
	struct
	{
		u8 min;
		u8 max;
	};
	u8 v[2];
};

typedef union Rng1U16 Rng1U16;
union Rng1U16
{
	struct
	{
		u16 min;
		u16 max;
	};
	u16 v[2];
};

typedef union Rng1U32 Rng1U32;
union Rng1U32
{
	struct
	{
		u32 min;
		u32 max;
	};
	u32 v[2];
};

typedef union Rng1S32 Rng1S32;
union Rng1S32
{
	struct
	{
		i32 min;
		i32 max;
	};
	i32 v[2];
};

typedef union Rng1U64 Rng1U64;
union Rng1U64
{
	struct
	{
		u64 min;
		u64 max;
	};
	u64 v[2];
};

typedef union Rng1S64 Rng1S64;
union Rng1S64
{
	struct
	{
		i64 min;
		i64 max;
	};
	i64 v[2];
};

typedef union Rng1F32 Rng1F32;
union Rng1F32
{
	struct
	{
		f32 min;
		f32 max;
	};
	f32 v[2];
};

typedef union Rng2F32 Rng2F32;
union Rng2F32
{
	struct
	{
		Vec2F32 min;
		Vec2F32 max;
	};
	struct
	{
		Vec2F32 p0;
		Vec2F32 p1;
	};
	struct
	{
		f32 x0;
		f32 y0;
		f32 x1;
		f32 y1;
	};
	Vec2F32 v[2];
};

typedef	u64	DenseTime;

typedef struct DateTime
{
	u16	us;	// 0-999 Micro
	u16	ms;	// 0-999 Mili
	u8	sec;	// 0-60
	u8	min;	// 0-60
	u8	hour;	// 0-24
	u8	day;	// 0-31
	u8	month;	// 0-12
	i32	year;	// -2.14T - 2.14T xd
}	DateTime;

#endif // !BASE_TYPES_H
