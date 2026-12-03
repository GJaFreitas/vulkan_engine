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

////////////////////////////////
//~ rjf: Vector Types

//- rjf: 2-vectors

typedef union Vec2F32 Vec2F32;
union Vec2F32
{
	struct
	{
		f32 x;
		f32 y;
	};
	f32 v[2];
};

typedef union Vec2I64 Vec2I64;
union Vec2I64
{
	struct
	{
		i64 x;
		i64 y;
	};
	i64 v[2];
};

typedef union Vec2I32 Vec2I32;
union Vec2I32
{
	struct
	{
		i32 x;
		i32 y;
	};
	i32 v[2];
};

typedef union Vec2I16 Vec2I16;
union Vec2I16
{
	struct
	{
		i16 x;
		i16 y;
	};
	i16 v[2];
};

//- rjf: 3-vectors

typedef union Vec3F32 Vec3F32;
union Vec3F32
{
	struct
	{
		f32 x;
		f32 y;
		f32 z;
	};
	struct
	{
		Vec2F32 xy;
		f32 _z0;
	};
	struct
	{
		f32 _x0;
		Vec2F32 yz;
	};
	f32 v[3];
};

typedef union Vec3I32 Vec3I32;
union Vec3I32
{
	struct
	{
		i32 x;
		i32 y;
		i32 z;
	};
	struct
	{
		Vec2I32 xy;
		i32 _z0;
	};
	struct
	{
		i32 _x0;
		Vec2I32 yz;
	};
	i32 v[3];
};

//- rjf: 4-vectors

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
	struct
	{
		Vec2F32 xy;
		Vec2F32 zw;
	};
	struct
	{
		Vec3F32 xyz;
		f32 _z0;
	};
	struct
	{
		f32 _x0;
		Vec3F32 yzw;
	};
	f32 v[4];
};

typedef union Vec4I32 Vec4I32;
union Vec4I32
{
	struct
	{
		i32 x;
		i32 y;
		i32 z;
		i32 w;
	};
	struct
	{
		Vec2I32 xy;
		Vec2I32 zw;
	};
	struct
	{
		Vec3I32 xyz;
		i32 _z0;
	};
	struct
	{
		i32 _x0;
		Vec3I32 yzw;
	};
	i32 v[4];
};

////////////////////////////////
//~ rjf: Matrix Types

typedef struct Mat3x3F32 Mat3x3F32;
struct Mat3x3F32
{
	f32 v[3][3];
};

typedef struct Mat4x4F32 Mat4x4F32;
struct Mat4x4F32
{
	f32 v[4][4];
};

////////////////////////////////
//~ rjf: Range Types

//- rjf: 1-range

typedef union Rng1U8 Rng1U8;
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

typedef union Rng1I32 Rng1I32;
union Rng1I32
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

typedef union Rng1I64 Rng1I64;
union Rng1I64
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

//- rjf: 2-range (rectangles)

typedef union Rng2I16 Rng2I16;
union Rng2I16
{
	struct
	{
		Vec2I16 min;
		Vec2I16 max;
	};
	struct
	{
		Vec2I16 p0;
		Vec2I16 p1;
	};
	struct
	{
		i16 x0;
		i16 y0;
		i16 x1;
		i16 y1;
	};
	Vec2I16 v[2];
};

typedef union Rng2I32 Rng2I32;
union Rng2I32
{
	struct
	{
		Vec2I32 min;
		Vec2I32 max;
	};
	struct
	{
		Vec2I32 p0;
		Vec2I32 p1;
	};
	struct
	{
		i32 x0;
		i32 y0;
		i32 x1;
		i32 y1;
	};
	Vec2I32 v[2];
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

typedef union Rng2I64 Rng2I64;
union Rng2I64
{
	struct
	{
		Vec2I64 min;
		Vec2I64 max;
	};
	struct
	{
		Vec2I64 p0;
		Vec2I64 p1;
	};
	struct
	{
		i64 x0;
		i64 y0;
		i64 x1;
		i64 y1;
	};
	Vec2I64 v[2];
};


/////////////
// Time types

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
