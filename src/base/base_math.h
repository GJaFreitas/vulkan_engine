#ifndef BASE_MATH_H
#define BASE_MATH_H

#include "base_types.h"
#include "base_core.h"

#define sqrt_f32(v)   sqrtf(v)
#define cbrt_f32(v)   cbrtf(v)
#define mod_f32(a, b) fmodf((a), (b))
#define pow_f32(b, e) powf((b), (e))
#define ceil_f32(v)   ceilf(v)
#define floor_f32(v)  floorf(v)
#define round_f32(v)  roundf(v)
#define abs_f32(v)    fabsf(v)
#define radians_from_turns_f32(v) ((v)*(2*3.1415926535897f))
#define turns_from_radians_f32(v) ((v)/(2*3.1415926535897f))
#define degrees_from_turns_f32(v) ((v)*360.f)
#define turns_from_degrees_f32(v) ((v)/360.f)
#define degrees_from_radians_f32(v) (degrees_from_turns_f32(turns_from_radians_f32(v)))
#define radians_from_degrees_f32(v) (radians_from_turns_f32(turns_from_degrees_f32(v)))
#define sin_f32(v)    sinf(radians_from_turns_f32(v))
#define cos_f32(v)    cosf(radians_from_turns_f32(v))
#define tan_f32(v)    tanf(radians_from_turns_f32(v))

#define sqrt_f64(v)   sqrt(v)
#define cbrt_f64(v)   cbrt(v)
#define mod_f64(a, b) fmod((a), (b))
#define pow_f64(b, e) pow((b), (e))
#define ceil_f64(v)   ceil(v)
#define floor_f64(v)  floor(v)
#define round_f64(v)  round(v)
#define abs_f64(v)    fabs(v)
#define radians_from_turns_f64(v) ((v)*(2*3.1415926535897))
#define turns_from_radians_f64(v) ((v)/(2*3.1415926535897))
#define degrees_from_turns_f64(v) ((v)*360.0)
#define turns_from_degrees_f64(v) ((v)/360.0)
#define degrees_from_radians_f64(v) (degrees_from_turns_f64(turns_from_radians_f64(v)))
#define radians_from_degrees_f64(v) (radians_from_turns_f64(turns_from_degrees_f64(v)))
#define sin_f64(v)    sin(radians_from_turns_f64(v))
#define cos_f64(v)    cos(radians_from_turns_f64(v))
#define tan_f64(v)    tan(radians_from_turns_f64(v))

f32	mix_1f32(f32 a, f32 b, f32 t);
f64	mix_1f64(f64 a, f64 b, f64 t);

/////////////
// Vector ops

#define v2f32(x, y)       vec_2f32((x), (y))
#define v2i64(x, y)       vec_2i64((x), (y))
#define v2i32(x, y)       vec_2i32((x), (y))
#define v2i16(x, y)       vec_2i16((x), (y))
#define v3f32(x, y, z)    vec_3f32((x), (y), (z))
#define v3i32(x, y, z)    vec_3i32((x), (y), (z))
#define v4f32(x, y, z, w) vec_4f32((x), (y), (z), (w))
#define v4i32(x, y, z, w) vec_4i32((x), (y), (z), (w))

Vec2F32		vec_2f32(f32 x, f32 y);
Vec2I64		vec_2i64(i64 x, i64 y);
Vec2I32		vec_2i32(i32 x, i32 y);
Vec2I16		vec_2i16(i16 x, i16 y);
Vec3F32		vec_3f32(f32 x, f32 y, f32 z);
Vec3I32		vec_3i32(i32 x, i32 y, i32 z);
Vec4F32		vec_4f32(f32 x, f32 y, f32 z, f32 w);
Vec4I32		vec_4i32(i32 x, i32 y, i32 z, i32 w);

Vec2F32		add_2f32(Vec2F32 a, Vec2F32 b);
Vec2F32		sub_2f32(Vec2F32 a, Vec2F32 b);
Vec2F32		mul_2f32(Vec2F32 a, Vec2F32 b);
Vec2F32		div_2f32(Vec2F32 a, Vec2F32 b);
Vec2F32		scale_2f32(Vec2F32 v, f32 s);
f32		dot_2f32(Vec2F32 a, Vec2F32 b);
f32		length_squared_2f32(Vec2F32 v);
f32		length_2f32(Vec2F32 v);
Vec2F32		normalize_2f32(Vec2F32 v);
Vec2F32		mix_2f32(Vec2F32 a, Vec2F32 b, f32 t);

Vec3F32		add_3f32(Vec3F32 a, Vec3F32 b);
Vec3F32		sub_3f32(Vec3F32 a, Vec3F32 b);
Vec3F32		mul_3f32(Vec3F32 a, Vec3F32 b);
Vec3F32		div_3f32(Vec3F32 a, Vec3F32 b);
Vec3F32		scale_3f32(Vec3F32 v, f32 s);
f32		dot_3f32(Vec3F32 a, Vec3F32 b);
Vec3F32		cross_3f32(Vec3F32 a, Vec3F32 b);
f32		length_squared_3f32(Vec3F32 v);
f32		length_3f32(Vec3F32 v);
Vec3F32		normalize_3f32(Vec3F32 v);
Vec3F32		mix_3f32(Vec3F32 a, Vec3F32 b, f32 t);

Vec4F32		add_4f32(Vec4F32 a, Vec4F32 b);
Vec4F32		sub_4f32(Vec4F32 a, Vec4F32 b);
Vec4F32		mul_4f32(Vec4F32 a, Vec4F32 b);
Vec4F32		div_4f32(Vec4F32 a, Vec4F32 b);
Vec4F32		scale_4f32(Vec4F32 v, f32 s);
f32		dot_4f32(Vec4F32 a, Vec4F32 b);
f32		length_squared_4f32(Vec4F32 v);
f32		length_4f32(Vec4F32 v);
Vec4F32		normalize_4f32(Vec4F32 v);
Vec4F32		mix_4f32(Vec4F32 a, Vec4F32 b, f32 t);

Vec2I64		vec_2i64(i64 x, i64 y);
Vec2I64		add_2i64(Vec2I64 a, Vec2I64 b);
Vec2I64		sub_2i64(Vec2I64 a, Vec2I64 b);
Vec2I64		mul_2i64(Vec2I64 a, Vec2I64 b);
Vec2I64		div_2i64(Vec2I64 a, Vec2I64 b);
Vec2I64		scale_2i64(Vec2I64 v, i64 s);
i64		dot_2i64(Vec2I64 a, Vec2I64 b);
i64		length_squared_2i64(Vec2I64 v);
i64		length_2i64(Vec2I64 v);
Vec2I64		mix_2i64(Vec2I64 a, Vec2I64 b, f32 t);

Vec2I32		vec_2i32(i32 x, i32 y);
Vec2I32		add_2i32(Vec2I32 a, Vec2I32 b);
Vec2I32		sub_2i32(Vec2I32 a, Vec2I32 b);
Vec2I32		mul_2i32(Vec2I32 a, Vec2I32 b);
Vec2I32		div_2i32(Vec2I32 a, Vec2I32 b);
Vec2I32		scale_2i32(Vec2I32 v, i32 s);
i32		dot_2i32(Vec2I32 a, Vec2I32 b);
i32		length_squared_2i32(Vec2I32 v);
i32		length_2i32(Vec2I32 v);
Vec2I32		mix_2i32(Vec2I32 a, Vec2I32 b, f32 t);

Vec2I16		vec_2i16(i16 x, i16 y);
Vec2I16		add_2i16(Vec2I16 a, Vec2I16 b);
Vec2I16		sub_2i16(Vec2I16 a, Vec2I16 b);
Vec2I16		mul_2i16(Vec2I16 a, Vec2I16 b);
Vec2I16		div_2i16(Vec2I16 a, Vec2I16 b);
Vec2I16		scale_2i16(Vec2I16 v, i16 s);
i16		dot_2i16(Vec2I16 a, Vec2I16 b);
i16		length_squared_2i16(Vec2I16 v);
i16		length_2i16(Vec2I16 v);
Vec2I16		mix_2i16(Vec2I16 a, Vec2I16 b, f32 t);

Vec3I32		vec_3i32(i32 x, i32 y, i32 z);
Vec3I32		add_3i32(Vec3I32 a, Vec3I32 b);
Vec3I32		sub_3i32(Vec3I32 a, Vec3I32 b);
Vec3I32		mul_3i32(Vec3I32 a, Vec3I32 b);
Vec3I32		div_3i32(Vec3I32 a, Vec3I32 b);
Vec3I32		scale_3i32(Vec3I32 v, i32 s);
i32		dot_3i32(Vec3I32 a, Vec3I32 b);
i32		length_squared_3i32(Vec3I32 v);
i32		length_3i32(Vec3I32 v);
Vec3I32		mix_3i32(Vec3I32 a, Vec3I32 b, f32 t);
Vec3I32		cross_3i32(Vec3I32 a, Vec3I32 b);

Vec4I32		vec_4i32(i32 x, i32 y, i32 z, i32 w);
Vec4I32		add_4i32(Vec4I32 a, Vec4I32 b);
Vec4I32		sub_4i32(Vec4I32 a, Vec4I32 b);
Vec4I32		mul_4i32(Vec4I32 a, Vec4I32 b);
Vec4I32		div_4i32(Vec4I32 a, Vec4I32 b);
Vec4I32		scale_4i32(Vec4I32 v, i32 s);
i32		dot_4i32(Vec4I32 a, Vec4I32 b);
i32		length_squared_4i32(Vec4I32 v);
i32		length_4i32(Vec4I32 v);
Vec4I32		mix_4i32(Vec4I32 a, Vec4I32 b, f32 t);

////////////
// Range ops

Rng1U8		rng_1u8(u8 min, u8 max);
Rng1U8		shift_1u8(Rng1U8 r, u8 x);
Rng1U8		pad_1u8(Rng1U8 r, u8 x);
u8		center_1u8(Rng1U8 r);
bool		contains_1u8(Rng1U8 r, u8 x);
u8		dim_1u8(Rng1U8 r);
Rng1U8		union_1u8(Rng1U8 a, Rng1U8 b);
Rng1U8		intersect_1u8(Rng1U8 a, Rng1U8 b);
u8		clamp_1u8(Rng1U8 r, u8 v);

Rng1U16		rng_1u16(u16 min, u16 max);
Rng1U16		shift_1u16(Rng1U16 r, u16 x);
Rng1U16		pad_1u16(Rng1U16 r, u16 x);
u16		center_1u16(Rng1U16 r);
bool		contains_1u16(Rng1U16 r, u16 x);
u16		dim_1u16(Rng1U16 r);
Rng1U16		union_1u16(Rng1U16 a, Rng1U16 b);
Rng1U16		intersect_1u16(Rng1U16 a, Rng1U16 b);
u16		clamp_1u16(Rng1U16 r, u16 v);

Rng1U32		rng_1u32(u32 min, u32 max);
Rng1U32		shift_1u32(Rng1U32 r, u32 x);
Rng1U32		pad_1u32(Rng1U32 r, u32 x);
u32		center_1u32(Rng1U32 r);
bool		contains_1u32(Rng1U32 r, u32 x);
u32		dim_1u32(Rng1U32 r);
Rng1U32		union_1u32(Rng1U32 a, Rng1U32 b);
Rng1U32		intersect_1u32(Rng1U32 a, Rng1U32 b);
u32		clamp_1u32(Rng1U32 r, u32 v);

Rng1I32		rng_1i32(i32 min, i32 max);
Rng1I32		shift_1i32(Rng1I32 r, i32 x);
Rng1I32		pad_1i32(Rng1I32 r, i32 x);
i32		center_1i32(Rng1I32 r);
bool		contains_1i32(Rng1I32 r, i32 x);
i32		dim_1i32(Rng1I32 r);
Rng1I32		union_1i32(Rng1I32 a, Rng1I32 b);
Rng1I32		intersect_1i32(Rng1I32 a, Rng1I32 b);
i32		clamp_1i32(Rng1I32 r, i32 v);

Rng1U64		rng_1u64(u64 min, u64 max);
Rng1U64		shift_1u64(Rng1U64 r, u64 x);
Rng1U64		pad_1u64(Rng1U64 r, u64 x);
u64		center_1u64(Rng1U64 r);
bool		contains_1u64(Rng1U64 r, u64 x);
u64		dim_1u64(Rng1U64 r);
Rng1U64		union_1u64(Rng1U64 a, Rng1U64 b);
Rng1U64		intersect_1u64(Rng1U64 a, Rng1U64 b);
u64		clamp_1u64(Rng1U64 r, u64 v);

Rng1I64		rng_1i64(i64 min, i64 max);
Rng1I64		shift_1i64(Rng1I64 r, i64 x);
Rng1I64		pad_1i64(Rng1I64 r, i64 x);
i64		center_1i64(Rng1I64 r);
bool		contains_1i64(Rng1I64 r, i64 x);
i64		dim_1i64(Rng1I64 r);
Rng1I64		union_1i64(Rng1I64 a, Rng1I64 b);
Rng1I64		intersect_1i64(Rng1I64 a, Rng1I64 b);
i64		clamp_1i64(Rng1I64 r, i64 v);

Rng1F32		rng_1f32(f32 min, f32 max);
Rng1F32		shift_1f32(Rng1F32 r, f32 x);
Rng1F32		pad_1f32(Rng1F32 r, f32 x);
f32		center_1f32(Rng1F32 r);
bool		contains_1f32(Rng1F32 r, f32 x);
f32		dim_1f32(Rng1F32 r);
Rng1F32		union_1f32(Rng1F32 a, Rng1F32 b);
Rng1F32		intersect_1f32(Rng1F32 a, Rng1F32 b);
f32		clamp_1f32(Rng1F32 r, f32 v);

Rng2I16		rng_2i16(Vec2I16 min, Vec2I16 max);
Rng2I16		shift_2i16(Rng2I16 r, Vec2I16 x);
Rng2I16		pad_2i16(Rng2I16 r, i16 x);
Vec2I16		center_2i16(Rng2I16 r);
bool		contains_2i16(Rng2I16 r, Vec2I16 x);
Vec2I16		dim_2i16(Rng2I16 r);
Rng2I16		union_2i16(Rng2I16 a, Rng2I16 b);
Rng2I16		intersect_2i16(Rng2I16 a, Rng2I16 b);
Vec2I16		clamp_2i16(Rng2I16 r, Vec2I16 v);

Rng2I32		rng_2i32(Vec2I32 min, Vec2I32 max);
Rng2I32		shift_2i32(Rng2I32 r, Vec2I32 x);
Rng2I32		pad_2i32(Rng2I32 r, i32 x);
Vec2I32		center_2i32(Rng2I32 r);
bool		contains_2i32(Rng2I32 r, Vec2I32 x);
Vec2I32		dim_2i32(Rng2I32 r);
Rng2I32		union_2i32(Rng2I32 a, Rng2I32 b);
Rng2I32		intersect_2i32(Rng2I32 a, Rng2I32 b);
Vec2I32		clamp_2i32(Rng2I32 r, Vec2I32 v);

Rng2I64		rng_2i64(Vec2I64 min, Vec2I64 max);
Rng2I64		shift_2i64(Rng2I64 r, Vec2I64 x);
Rng2I64		pad_2i64(Rng2I64 r, i64 x);
Vec2I64		center_2i64(Rng2I64 r);
bool		contains_2i64(Rng2I64 r, Vec2I64 x);
Vec2I64		dim_2i64(Rng2I64 r);
Rng2I64		union_2i64(Rng2I64 a, Rng2I64 b);
Rng2I64		intersect_2i64(Rng2I64 a, Rng2I64 b);
Vec2I64		clamp_2i64(Rng2I64 r, Vec2I64 v);

Rng2F32		rng_2f32(Vec2F32 min, Vec2F32 max);
Vec2F32		center_2f32(Rng2F32 r);
bool		contains_2f32(Rng2F32 r, Vec2F32 x);
Vec2F32		dim_2f32(Rng2F32 r);
Rng2F32		union_2f32(Rng2F32 a, Rng2F32 b);
Rng2F32		intersect_2f32(Rng2F32 a, Rng2F32 b);
Vec2F32		clamp_2f32(Rng2F32 r, Vec2F32 v);

// 1D Range Macros
#define r1u8(min, max)       rng_1u8((min), (max))
#define r1u8s(min, size)     r1u8((min), (min)+(size))

#define r1u16(min, max)      rng_1u16((min), (max))
#define r1u16s(min, size)    r1u16((min), (min)+(size))

#define r1u32(min, max)      rng_1u32((min), (max))
#define r1u32s(min, size)    r1u32((min), (min)+(size))

#define r1i32(min, max)      rng_1i32((min), (max))
#define r1i32s(min, size)    r1i32((min), (min)+(size))

#define r1u64(min, max)      rng_1u64((min), (max))
#define r1u64s(min, size)    r1u64((min), (min)+(size))

#define r1i64(min, max)      rng_1i64((min), (max))
#define r1i64s(min, size)    r1i64((min), (min)+(size))

#define r1f32(min, max)      rng_1f32((min), (max))
#define r1f32s(min, size)    r1f32((min), (min)+(size))

// 2D Range Macros
#define r2i16(min, max)      rng_2i16((min), (max))
#define r2i16s(min, size)    r2i16((min), add_2i16((min), (size)))
#define r2i16p(x, y, z, w)   r2i16(v2i16((x), (y)), v2i16((z), (w)))

#define r2i32(min, max)      rng_2i32((min), (max))
#define r2i32s(min, size)    r2i32((min), add_2i32((min), (size)))
#define r2i32p(x, y, z, w)   r2i32(v2i32((x), (y)), v2i32((z), (w)))

#define r2i64(min, max)      rng_2i64((min), (max))
#define r2i64s(min, size)    r2i64((min), add_2i64((min), (size)))
#define r2i64p(x, y, z, w)   r2i64(v2i64((x), (y)), v2i64((z), (w)))

#define r2f32(min, max)      rng_2f32((min), (max))
#define r2f32s(min, size)    r2f32((min), add_2f32((min), (size)))
#define r2f32p(x, y, z, w)   r2f32(v2f32((x), (y)), v2f32((z), (w)))

Rng1U64	range_from_n_idx_n_count_m_count(u64 n_idx, u64 n_count, u64 m_count);

////////////////////////////////
//~ Matrix Types (Column-Major, cglm-compatible)

typedef union Mat2x2F32 Mat2x2F32;
union Mat2x2F32
{
	Vec2F32 cols[2];
	f32     v[2][2];
	f32     e[4];
	mat2    cglm;
};
StaticAssert(sizeof(Mat2x2F32) == sizeof(mat2));

typedef union Mat3x3F32 Mat3x3F32;
union Mat3x3F32
{
	Vec3F32 cols[3];
	f32     v[3][3];
	f32     e[9];
	mat3    cglm;
};
StaticAssert(sizeof(Mat3x3F32) == sizeof(mat3));

typedef union Mat4x4F32 Mat4x4F32;
union Mat4x4F32
{
	Vec4F32 cols[4];
	f32     v[4][4];
	f32     e[16];
	mat4    cglm;
};
StaticAssert(sizeof(Mat4x4F32) == sizeof(mat4));

////////////////////////////////
//~ Matrix Constructors & Macros

static inline Mat2x2F32
mat_2x2f32(Vec2F32 c0, Vec2F32 c1)
{
	Mat2x2F32 m = { .cols = { c0, c1 } };
	return m;
}

static inline Mat2x2F32
mat_2x2f32_diag(f32 d)
{
	Mat2x2F32 m = {
		.v = {
			{ d, 0.0f },
			{ 0.0f, d },
		}
	};
	return m;
}

static inline Mat3x3F32
mat_3x3f32(Vec3F32 c0, Vec3F32 c1, Vec3F32 c2)
{
	Mat3x3F32 m = { .cols = { c0, c1, c2 } };
	return m;
}

static inline Mat3x3F32
mat_3x3f32_diag(f32 d)
{
	Mat3x3F32 m = {
		.v = {
			{ d, 0.0f, 0.0f },
			{ 0.0f, d, 0.0f },
			{ 0.0f, 0.0f, d },
		}
	};
	return m;
}

static inline Mat4x4F32
mat_4x4f32(Vec4F32 c0, Vec4F32 c1, Vec4F32 c2, Vec4F32 c3)
{
	Mat4x4F32 m = { .cols = { c0, c1, c2, c3 } };
	return m;
}

static inline Mat4x4F32
mat_4x4f32_diag(f32 d)
{
	Mat4x4F32 m = {
		.v = {
			{ d, 0.0f, 0.0f, 0.0f },
			{ 0.0f, d, 0.0f, 0.0f },
			{ 0.0f, 0.0f, d, 0.0f },
			{ 0.0f, 0.0f, 0.0f, d },
		}
	};
	return m;
}

#define m2f32(c0, c1)         mat_2x2f32((c0), (c1))
#define m2f32_d(d)            mat_2x2f32_diag((d))
#define m2f32_id()            mat_2x2f32_diag(1.0f)

#define m3f32(c0, c1, c2)     mat_3x3f32((c0), (c1), (c2))
#define m3f32_d(d)            mat_3x3f32_diag((d))
#define m3f32_id()            mat_3x3f32_diag(1.0f)

#define m4f32(c0, c1, c2, c3) mat_4x4f32((c0), (c1), (c2), (c3))
#define m4f32_d(d)            mat_4x4f32_diag((d))
#define m4f32_id()            mat_4x4f32_diag(1.0f)

/////////////
// Rgba stuff

Vec4F32 rgba_from_u32(u32 hex);
u32 u32_from_rgba(Vec4F32 rgba);

#endif // !BASE_MATH_H
