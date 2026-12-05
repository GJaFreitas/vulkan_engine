#include "base_math.h"
#include "base_types.h"

Rng1U64	range_from_n_idx_n_count_m_count(u64 n_idx, u64 n_count, u64 m_count)
{
	u64	portion_for_each_idx = m_count / n_count;
	u64	left_over_portion = m_count % n_count;

	// Workers before this idx were given portions before which shifts the
	// idx forward 
	u64	left_over_amount_before_n_idx = Min(n_idx, left_over_portion);
	u64	lane_base_idx = n_idx * portion_for_each_idx + left_over_amount_before_n_idx;
	u64	lane_base_idx_clamped = Min(lane_base_idx, m_count);

	u64	left_over_for_n_idx = (n_idx < left_over_portion) ? 1 : 0;
	u64	lane_base_end_idx = lane_base_idx_clamped + portion_for_each_idx + left_over_for_n_idx;
	u64	lane_base_end_idx_clamped = Max(lane_base_end_idx, m_count);

	Rng1U64	result = rng_1u64(lane_base_idx_clamped, lane_base_end_idx_clamped);
	return result;
}

f32	mix_1f32(f32 a, f32 b, f32 t)
{
	f32 c = (a + (b-a) * Clamp(0.f, t, 1.f));
	return c;
}

f64	mix_1f64(f64 a, f64 b, f64 t)
{
	f64 c = (a + (b-a) * Clamp(0.0, t, 1.0));
	return c;
}

/////////////
// Vector ops

//- Constructors

Vec2F32 vec_2f32(f32 x, f32 y)               {Vec2F32 v = {x, y}; return v;}
Vec3F32 vec_3f32(f32 x, f32 y, f32 z)        {Vec3F32 v = {x, y, z}; return v;}
Vec4F32 vec_4f32(f32 x, f32 y, f32 z, f32 w) {Vec4F32 v = {x, y, z, w}; return v;}

Vec2F32 mix_2f32(Vec2F32 a, Vec2F32 b, f32 t) {Vec2F32 c; glm_vec2_lerp(a.v, b.v, t, c.v); return c;}
Vec3F32 mix_3f32(Vec3F32 a, Vec3F32 b, f32 t) {Vec3F32 c; glm_vec3_lerp(a.v, b.v, t, c.v); return c;}
Vec4F32 mix_4f32(Vec4F32 a, Vec4F32 b, f32 t) {Vec4F32 c; glm_vec4_lerp(a.v, b.v, t, c.v); return c;}

//- Float 2-vector operations (cglm)

Vec2F32 add_2f32(Vec2F32 a, Vec2F32 b)        {Vec2F32 c; glm_vec2_add(a.v, b.v, c.v); return c;}
Vec2F32 sub_2f32(Vec2F32 a, Vec2F32 b)        {Vec2F32 c; glm_vec2_sub(a.v, b.v, c.v); return c;}
Vec2F32 mul_2f32(Vec2F32 a, Vec2F32 b)        {Vec2F32 c; glm_vec2_mul(a.v, b.v, c.v); return c;}
Vec2F32 div_2f32(Vec2F32 a, Vec2F32 b)        {Vec2F32 c; glm_vec2_div(a.v, b.v, c.v); return c;}
Vec2F32 scale_2f32(Vec2F32 v, f32 s)          {Vec2F32 c; glm_vec2_scale(v.v, s, c.v); return c;}
f32     dot_2f32(Vec2F32 a, Vec2F32 b)        {return glm_vec2_dot(a.v, b.v);}
f32     length_squared_2f32(Vec2F32 v)        {return glm_vec2_norm2(v.v);}
f32     length_2f32(Vec2F32 v)                {return glm_vec2_norm(v.v);}
Vec2F32 normalize_2f32(Vec2F32 v)             {Vec2F32 c; glm_vec2_normalize_to(v.v, c.v); return c;}

//- Float 3-vector operations (cglm)

Vec3F32 add_3f32(Vec3F32 a, Vec3F32 b)        {Vec3F32 c; glm_vec3_add(a.v, b.v, c.v); return c;}
Vec3F32 sub_3f32(Vec3F32 a, Vec3F32 b)        {Vec3F32 c; glm_vec3_sub(a.v, b.v, c.v); return c;}
Vec3F32 mul_3f32(Vec3F32 a, Vec3F32 b)        {Vec3F32 c; glm_vec3_mul(a.v, b.v, c.v); return c;}
Vec3F32 div_3f32(Vec3F32 a, Vec3F32 b)        {Vec3F32 c; glm_vec3_div(a.v, b.v, c.v); return c;}
Vec3F32 scale_3f32(Vec3F32 v, f32 s)          {Vec3F32 c; glm_vec3_scale(v.v, s, c.v); return c;}
f32     dot_3f32(Vec3F32 a, Vec3F32 b)        {return glm_vec3_dot(a.v, b.v);}
Vec3F32 cross_3f32(Vec3F32 a, Vec3F32 b)      {Vec3F32 c; glm_vec3_cross(a.v, b.v, c.v); return c;}
f32     length_squared_3f32(Vec3F32 v)        {return glm_vec3_norm2(v.v);}
f32     length_3f32(Vec3F32 v)                {return glm_vec3_norm(v.v);}
Vec3F32 normalize_3f32(Vec3F32 v)             {Vec3F32 c; glm_vec3_normalize_to(v.v, c.v); return c;}

//- Float 4-vector operations (cglm)

Vec4F32 add_4f32(Vec4F32 a, Vec4F32 b)        {Vec4F32 c; glm_vec4_add(a.v, b.v, c.v); return c;}
Vec4F32 sub_4f32(Vec4F32 a, Vec4F32 b)        {Vec4F32 c; glm_vec4_sub(a.v, b.v, c.v); return c;}
Vec4F32 mul_4f32(Vec4F32 a, Vec4F32 b)        {Vec4F32 c; glm_vec4_mul(a.v, b.v, c.v); return c;}
Vec4F32 div_4f32(Vec4F32 a, Vec4F32 b)        {Vec4F32 c; glm_vec4_div(a.v, b.v, c.v); return c;}
Vec4F32 scale_4f32(Vec4F32 v, f32 s)          {Vec4F32 c; glm_vec4_scale(v.v, s, c.v); return c;}
f32     dot_4f32(Vec4F32 a, Vec4F32 b)        {return glm_vec4_dot(a.v, b.v);}
f32     length_squared_4f32(Vec4F32 v)        {return glm_vec4_norm2(v.v);}
f32     length_4f32(Vec4F32 v)                {return glm_vec4_norm(v.v);}
Vec4F32 normalize_4f32(Vec4F32 v)             {Vec4F32 c; glm_vec4_normalize_to(v.v, c.v); return c;}

Vec2I64 vec_2i64(i64 x, i64 y)                         {Vec2I64 v = {x, y}; return v;}
Vec2I64 add_2i64(Vec2I64 a, Vec2I64 b)                 {Vec2I64 c = {a.x+b.x, a.y+b.y}; return c;}
Vec2I64 sub_2i64(Vec2I64 a, Vec2I64 b)                 {Vec2I64 c = {a.x-b.x, a.y-b.y}; return c;}
Vec2I64 mul_2i64(Vec2I64 a, Vec2I64 b)                 {Vec2I64 c = {a.x*b.x, a.y*b.y}; return c;}
Vec2I64 div_2i64(Vec2I64 a, Vec2I64 b)                 {Vec2I64 c = {a.x/b.x, a.y/b.y}; return c;}
Vec2I64 scale_2i64(Vec2I64 v, i64 s)                   {Vec2I64 c = {v.x*s, v.y*s}; return c;}
i64 dot_2i64(Vec2I64 a, Vec2I64 b)                     {i64 c = a.x*b.x + a.y*b.y; return c;}
i64 length_squared_2i64(Vec2I64 v)                     {i64 c = v.x*v.x + v.y*v.y; return c;}
i64 length_2i64(Vec2I64 v)                             {i64 c = (i64)sqrt_f64((f64)(v.x*v.x + v.y*v.y)); return c;}
Vec2I64 mix_2i64(Vec2I64 a, Vec2I64 b, f32 t)          {Vec2I64 c = {(i64)mix_1f32((f32)a.x, (f32)b.x, t), (i64)mix_1f32((f32)a.y, (f32)b.y, t)}; return c;}

Vec2I32 vec_2i32(i32 x, i32 y)                         {Vec2I32 v = {x, y}; return v;}
Vec2I32 add_2i32(Vec2I32 a, Vec2I32 b)                 {Vec2I32 c = {a.x+b.x, a.y+b.y}; return c;}
Vec2I32 sub_2i32(Vec2I32 a, Vec2I32 b)                 {Vec2I32 c = {a.x-b.x, a.y-b.y}; return c;}
Vec2I32 mul_2i32(Vec2I32 a, Vec2I32 b)                 {Vec2I32 c = {a.x*b.x, a.y*b.y}; return c;}
Vec2I32 div_2i32(Vec2I32 a, Vec2I32 b)                 {Vec2I32 c = {a.x/b.x, a.y/b.y}; return c;}
Vec2I32 scale_2i32(Vec2I32 v, i32 s)                   {Vec2I32 c = {v.x*s, v.y*s}; return c;}
i32 dot_2i32(Vec2I32 a, Vec2I32 b)                     {i32 c = a.x*b.x + a.y*b.y; return c;}
i32 length_squared_2i32(Vec2I32 v)                     {i32 c = v.x*v.x + v.y*v.y; return c;}
i32 length_2i32(Vec2I32 v)                             {i32 c = (i32)sqrt_f32((f32)v.x*(f32)v.x + (f32)v.y*(f32)v.y); return c;}
Vec2I32 mix_2i32(Vec2I32 a, Vec2I32 b, f32 t)          {Vec2I32 c = {(i32)mix_1f32((f32)a.x, (f32)b.x, t), (i32)mix_1f32((f32)a.y, (f32)b.y, t)}; return c;}

Vec2I16 vec_2i16(i16 x, i16 y)                         {Vec2I16 v = {x, y}; return v;}
Vec2I16 add_2i16(Vec2I16 a, Vec2I16 b)                 {Vec2I16 c = {(i16)(a.x+b.x), (i16)(a.y+b.y)}; return c;}
Vec2I16 sub_2i16(Vec2I16 a, Vec2I16 b)                 {Vec2I16 c = {(i16)(a.x-b.x), (i16)(a.y-b.y)}; return c;}
Vec2I16 mul_2i16(Vec2I16 a, Vec2I16 b)                 {Vec2I16 c = {(i16)(a.x*b.x), (i16)(a.y*b.y)}; return c;}
Vec2I16 div_2i16(Vec2I16 a, Vec2I16 b)                 {Vec2I16 c = {(i16)(a.x/b.x), (i16)(a.y/b.y)}; return c;}
Vec2I16 scale_2i16(Vec2I16 v, i16 s)                   {Vec2I16 c = {(i16)(v.x*s), (i16)(v.y*s)}; return c;}
i16 dot_2i16(Vec2I16 a, Vec2I16 b)                     {i16 c = a.x*b.x + a.y*b.y; return c;}
i16 length_squared_2i16(Vec2I16 v)                     {i16 c = v.x*v.x + v.y*v.y; return c;}
i16 length_2i16(Vec2I16 v)                             {i16 c = (i16)sqrt_f32((f32)(v.x*v.x + v.y*v.y)); return c;}
Vec2I16 mix_2i16(Vec2I16 a, Vec2I16 b, f32 t)          {Vec2I16 c = {(i16)mix_1f32((f32)a.x, (f32)b.x, t), (i16)mix_1f32((f32)a.y, (f32)b.y, t)}; return c;}

Vec3I32 vec_3i32(i32 x, i32 y, i32 z)                  {Vec3I32 v = {x, y, z}; return v;}
Vec3I32 add_3i32(Vec3I32 a, Vec3I32 b)                 {Vec3I32 c = {a.x+b.x, a.y+b.y, a.z+b.z}; return c;}
Vec3I32 sub_3i32(Vec3I32 a, Vec3I32 b)                 {Vec3I32 c = {a.x-b.x, a.y-b.y, a.z-b.z}; return c;}
Vec3I32 mul_3i32(Vec3I32 a, Vec3I32 b)                 {Vec3I32 c = {a.x*b.x, a.y*b.y, a.z*b.z}; return c;}
Vec3I32 div_3i32(Vec3I32 a, Vec3I32 b)                 {Vec3I32 c = {a.x/b.x, a.y/b.y, a.z/b.z}; return c;}
Vec3I32 scale_3i32(Vec3I32 v, i32 s)                   {Vec3I32 c = {v.x*s, v.y*s, v.z*s}; return c;}
i32 dot_3i32(Vec3I32 a, Vec3I32 b)                     {i32 c = a.x*b.x + a.y*b.y + a.z*b.z; return c;}
i32 length_squared_3i32(Vec3I32 v)                     {i32 c = v.x*v.x + v.y*v.y + v.z*v.z; return c;}
i32 length_3i32(Vec3I32 v)                             {i32 c = (i32)sqrt_f32((f32)(v.x*v.x + v.y*v.y + v.z*v.z)); return c;}
Vec3I32 mix_3i32(Vec3I32 a, Vec3I32 b, f32 t)          {Vec3I32 c = {(i32)mix_1f32((f32)a.x, (f32)b.x, t), (i32)mix_1f32((f32)a.y, (f32)b.y, t), (i32)mix_1f32((f32)a.z, (f32)b.z, t)}; return c;}
Vec3I32 cross_3i32(Vec3I32 a, Vec3I32 b)               {Vec3I32 c = {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x}; return c;}

Vec4I32 vec_4i32(i32 x, i32 y, i32 z, i32 w)           {Vec4I32 v = {x, y, z, w}; return v;}
Vec4I32 add_4i32(Vec4I32 a, Vec4I32 b)                 {Vec4I32 c = {a.x+b.x, a.y+b.y, a.z+b.z, a.w+b.w}; return c;}
Vec4I32 sub_4i32(Vec4I32 a, Vec4I32 b)                 {Vec4I32 c = {a.x-b.x, a.y-b.y, a.z-b.z, a.w-b.w}; return c;}
Vec4I32 mul_4i32(Vec4I32 a, Vec4I32 b)                 {Vec4I32 c = {a.x*b.x, a.y*b.y, a.z*b.z, a.w*b.w}; return c;}
Vec4I32 div_4i32(Vec4I32 a, Vec4I32 b)                 {Vec4I32 c = {a.x/b.x, a.y/b.y, a.z/b.z, a.w/b.w}; return c;}
Vec4I32 scale_4i32(Vec4I32 v, i32 s)                   {Vec4I32 c = {v.x*s, v.y*s, v.z*s, v.w*s}; return c;}
i32 dot_4i32(Vec4I32 a, Vec4I32 b)                     {i32 c = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w; return c;}
i32 length_squared_4i32(Vec4I32 v)                     {i32 c = v.x*v.x + v.y*v.y + v.z*v.z + v.w*v.w; return c;}
i32 length_4i32(Vec4I32 v)                             {i32 c = (i32)sqrt_f32((f32)(v.x*v.x + v.y*v.y + v.z*v.z + v.w*v.w)); return c;}
Vec4I32 mix_4i32(Vec4I32 a, Vec4I32 b, f32 t)          {Vec4I32 c = {(i32)mix_1f32((f32)a.x, (f32)b.x, t), (i32)mix_1f32((f32)a.y, (f32)b.y, t), (i32)mix_1f32((f32)a.z, (f32)b.z, t), (i32)mix_1f32((f32)a.w, (f32)b.w, t)}; return c;}

////////////
// Range ops

Rng1U8 rng_1u8(u8 min, u8 max)                         {Rng1U8 r = {min, max}; if(r.min > r.max) { Swap(u8, r.min, r.max); } return r;}
Rng1U8 shift_1u8(Rng1U8 r, u8 x)                       {r.min += x; r.max += x; return r;}
Rng1U8 pad_1u8(Rng1U8 r, u8 x)                         {r.min -= x; r.max += x; return r;}
u8 center_1u8(Rng1U8 r)                                {u8 c = (r.min+r.max)/2; return c;}
bool contains_1u8(Rng1U8 r, u8 x)                       {bool c = (r.min <= x && x < r.max); return c;}
u8 dim_1u8(Rng1U8 r)                                   {u8 c = ((r.max > r.min) ? (r.max - r.min) : 0); return c;}
Rng1U8 union_1u8(Rng1U8 a, Rng1U8 b)                   {Rng1U8 c = {Min(a.min, b.min), Max(a.max, b.max)}; return c;}
Rng1U8 intersect_1u8(Rng1U8 a, Rng1U8 b)               {Rng1U8 c = {Max(a.min, b.min), Min(a.max, b.max)}; return c;}
u8 clamp_1u8(Rng1U8 r, u8 v)                           {v = Clamp(r.min, v, r.max); return v;}

Rng1U16 rng_1u16(u16 min, u16 max)                     {Rng1U16 r = {min, max}; if(r.min > r.max) { Swap(u16, r.min, r.max); } return r;}
Rng1U16 shift_1u16(Rng1U16 r, u16 x)                   {r.min += x; r.max += x; return r;}
Rng1U16 pad_1u16(Rng1U16 r, u16 x)                     {r.min -= x; r.max += x; return r;}
u16 center_1u16(Rng1U16 r)                             {u16 c = (r.min+r.max)/2; return c;}
bool contains_1u16(Rng1U16 r, u16 x)                    {bool c = (r.min <= x && x < r.max); return c;}
u16 dim_1u16(Rng1U16 r)                                {u16 c = ((r.max > r.min) ? (r.max - r.min) : 0); return c;}
Rng1U16 union_1u16(Rng1U16 a, Rng1U16 b)               {Rng1U16 c = {Min(a.min, b.min), Max(a.max, b.max)}; return c;}
Rng1U16 intersect_1u16(Rng1U16 a, Rng1U16 b)           {Rng1U16 c = {Max(a.min, b.min), Min(a.max, b.max)}; return c;}
u16 clamp_1u16(Rng1U16 r, u16 v)                       {v = Clamp(r.min, v, r.max); return v;}

Rng1U32 rng_1u32(u32 min, u32 max)                     {Rng1U32 r = {min, max}; if(r.min > r.max) { Swap(u32, r.min, r.max); } return r;}
Rng1U32 shift_1u32(Rng1U32 r, u32 x)                   {r.min += x; r.max += x; return r;}
Rng1U32 pad_1u32(Rng1U32 r, u32 x)                     {r.min -= x; r.max += x; return r;}
u32 center_1u32(Rng1U32 r)                             {u32 c = (r.min+r.max)/2; return c;}
bool contains_1u32(Rng1U32 r, u32 x)                    {bool c = (r.min <= x && x < r.max); return c;}
u32 dim_1u32(Rng1U32 r)                                {u32 c = ((r.max > r.min) ? (r.max - r.min) : 0); return c;}
Rng1U32 union_1u32(Rng1U32 a, Rng1U32 b)               {Rng1U32 c = {Min(a.min, b.min), Max(a.max, b.max)}; return c;}
Rng1U32 intersect_1u32(Rng1U32 a, Rng1U32 b)           {Rng1U32 c = {Max(a.min, b.min), Min(a.max, b.max)}; return c;}
u32 clamp_1u32(Rng1U32 r, u32 v)                       {v = Clamp(r.min, v, r.max); return v;}

Rng1I32 rng_1i32(i32 min, i32 max)                     {Rng1I32 r = {min, max}; if(r.min > r.max) { Swap(i32, r.min, r.max); } return r;}
Rng1I32 shift_1i32(Rng1I32 r, i32 x)                   {r.min += x; r.max += x; return r;}
Rng1I32 pad_1i32(Rng1I32 r, i32 x)                     {r.min -= x; r.max += x; return r;}
i32 center_1i32(Rng1I32 r)                             {i32 c = (r.min+r.max)/2; return c;}
bool contains_1i32(Rng1I32 r, i32 x)                    {bool c = (r.min <= x && x < r.max); return c;}
i32 dim_1i32(Rng1I32 r)                                {i32 c = ((r.max > r.min) ? (r.max - r.min) : 0); return c;}
Rng1I32 union_1i32(Rng1I32 a, Rng1I32 b)               {Rng1I32 c = {Min(a.min, b.min), Max(a.max, b.max)}; return c;}
Rng1I32 intersect_1i32(Rng1I32 a, Rng1I32 b)           {Rng1I32 c = {Max(a.min, b.min), Min(a.max, b.max)}; return c;}
i32 clamp_1i32(Rng1I32 r, i32 v)                       {v = Clamp(r.min, v, r.max); return v;}

Rng1U64 rng_1u64(u64 min, u64 max)                     {Rng1U64 r = {min, max}; if(r.min > r.max) { Swap(u64, r.min, r.max); } return r;}
Rng1U64 shift_1u64(Rng1U64 r, u64 x)                   {r.min += x; r.max += x; return r;}
Rng1U64 pad_1u64(Rng1U64 r, u64 x)                     {r.min -= x; r.max += x; return r;}
u64 center_1u64(Rng1U64 r)                             {u64 c = (r.min+r.max)/2; return c;}
bool contains_1u64(Rng1U64 r, u64 x)                    {bool c = (r.min <= x && x < r.max); return c;}
u64 dim_1u64(Rng1U64 r)                                {u64 c = ((r.max > r.min) ? (r.max - r.min) : 0); return c;}
Rng1U64 union_1u64(Rng1U64 a, Rng1U64 b)               {Rng1U64 c = {Min(a.min, b.min), Max(a.max, b.max)}; return c;}
Rng1U64 intersect_1u64(Rng1U64 a, Rng1U64 b)           {Rng1U64 c = {Max(a.min, b.min), Min(a.max, b.max)}; return c;}
u64 clamp_1u64(Rng1U64 r, u64 v)                       {v = Clamp(r.min, v, r.max); return v;}

Rng1I64 rng_1i64(i64 min, i64 max)                     {Rng1I64 r = {min, max}; if(r.min > r.max) { Swap(i64, r.min, r.max); } return r;}
Rng1I64 shift_1i64(Rng1I64 r, i64 x)                   {r.min += x; r.max += x; return r;}
Rng1I64 pad_1i64(Rng1I64 r, i64 x)                     {r.min -= x; r.max += x; return r;}
i64 center_1i64(Rng1I64 r)                             {i64 c = (r.min+r.max)/2; return c;}
bool contains_1i64(Rng1I64 r, i64 x)                    {bool c = (r.min <= x && x < r.max); return c;}
i64 dim_1i64(Rng1I64 r)                                {i64 c = ((r.max > r.min) ? (r.max - r.min) : 0); return c;}
Rng1I64 union_1i64(Rng1I64 a, Rng1I64 b)               {Rng1I64 c = {Min(a.min, b.min), Max(a.max, b.max)}; return c;}
Rng1I64 intersect_1i64(Rng1I64 a, Rng1I64 b)           {Rng1I64 c = {Max(a.min, b.min), Min(a.max, b.max)}; return c;}
i64 clamp_1i64(Rng1I64 r, i64 v)                       {v = Clamp(r.min, v, r.max); return v;}

Rng1F32 rng_1f32(f32 min, f32 max)                     {Rng1F32 r = {min, max}; if(r.min > r.max) { Swap(f32, r.min, r.max); } return r;}
Rng1F32 shift_1f32(Rng1F32 r, f32 x)                   {r.min += x; r.max += x; return r;}
Rng1F32 pad_1f32(Rng1F32 r, f32 x)                     {r.min -= x; r.max += x; return r;}
f32 center_1f32(Rng1F32 r)                             {f32 c = (r.min+r.max)/2; return c;}
bool contains_1f32(Rng1F32 r, f32 x)                    {bool c = (r.min <= x && x < r.max); return c;}
f32 dim_1f32(Rng1F32 r)                                {f32 c = ((r.max > r.min) ? (r.max - r.min) : 0); return c;}
Rng1F32 union_1f32(Rng1F32 a, Rng1F32 b)               {Rng1F32 c = {Min(a.min, b.min), Max(a.max, b.max)}; return c;}
Rng1F32 intersect_1f32(Rng1F32 a, Rng1F32 b)           {Rng1F32 c = {Max(a.min, b.min), Min(a.max, b.max)}; return c;}
f32 clamp_1f32(Rng1F32 r, f32 v)                       {v = Clamp(r.min, v, r.max); return v;}

Rng2I16 rng_2i16(Vec2I16 min, Vec2I16 max)             {Rng2I16 r = {min, max}; return r;}
Rng2I16 shift_2i16(Rng2I16 r, Vec2I16 x)               {r.min = add_2i16(r.min, x); r.max = add_2i16(r.max, x); return r;}
Rng2I16 pad_2i16(Rng2I16 r, i16 x)                     {Vec2I16 xv = {x, x}; r.min = sub_2i16(r.min, xv); r.max = add_2i16(r.max, xv); return r;}
Vec2I16 center_2i16(Rng2I16 r)                         {Vec2I16 c = {(i16)((r.min.x+r.max.x)/2), (i16)((r.min.y+r.max.y)/2)}; return c;}
bool contains_2i16(Rng2I16 r, Vec2I16 x)                {bool c = (r.min.x <= x.x && x.x < r.max.x && r.min.y <= x.y && x.y < r.max.y); return c;}
Vec2I16 dim_2i16(Rng2I16 r)                            {Vec2I16 dim = {(i16)(((r.max.x > r.min.x) ? (r.max.x - r.min.x) : 0)), (i16)(((r.max.y > r.min.y) ? (r.max.y - r.min.y) : 0))}; return dim;}
Rng2I16 union_2i16(Rng2I16 a, Rng2I16 b)               {Rng2I16 c; c.p0.x = Min(a.min.x, b.min.x); c.p0.y = Min(a.min.y, b.min.y); c.p1.x = Max(a.max.x, b.max.x); c.p1.y = Max(a.max.y, b.max.y); return c;}
Rng2I16 intersect_2i16(Rng2I16 a, Rng2I16 b)           {Rng2I16 c; c.p0.x = Max(a.min.x, b.min.x); c.p0.y = Max(a.min.y, b.min.y); c.p1.x = Min(a.max.x, b.max.x); c.p1.y = Min(a.max.y, b.max.y); return c;}
Vec2I16 clamp_2i16(Rng2I16 r, Vec2I16 v)               {v.x = Clamp(r.min.x, v.x, r.max.x); v.y = Clamp(r.min.y, v.y, r.max.y); return v;}

Rng2I32 rng_2i32(Vec2I32 min, Vec2I32 max)             {Rng2I32 r = {min, max}; return r;}
Rng2I32 shift_2i32(Rng2I32 r, Vec2I32 x)               {r.min = add_2i32(r.min, x); r.max = add_2i32(r.max, x); return r;}
Rng2I32 pad_2i32(Rng2I32 r, i32 x)                     {Vec2I32 xv = {x, x}; r.min = sub_2i32(r.min, xv); r.max = add_2i32(r.max, xv); return r;}
Vec2I32 center_2i32(Rng2I32 r)                         {Vec2I32 c = {(r.min.x+r.max.x)/2, (r.min.y+r.max.y)/2}; return c;}
bool contains_2i32(Rng2I32 r, Vec2I32 x)                {bool c = (r.min.x <= x.x && x.x < r.max.x && r.min.y <= x.y && x.y < r.max.y); return c;}
Vec2I32 dim_2i32(Rng2I32 r)                            {Vec2I32 dim = {((r.max.x > r.min.x) ? (r.max.x - r.min.x) : 0), ((r.max.y > r.min.y) ? (r.max.y - r.min.y) : 0)}; return dim;}
Rng2I32 union_2i32(Rng2I32 a, Rng2I32 b)               {Rng2I32 c; c.p0.x = Min(a.min.x, b.min.x); c.p0.y = Min(a.min.y, b.min.y); c.p1.x = Max(a.max.x, b.max.x); c.p1.y = Max(a.max.y, b.max.y); return c;}
Rng2I32 intersect_2i32(Rng2I32 a, Rng2I32 b)           {Rng2I32 c; c.p0.x = Max(a.min.x, b.min.x); c.p0.y = Max(a.min.y, b.min.y); c.p1.x = Min(a.max.x, b.max.x); c.p1.y = Min(a.max.y, b.max.y); return c;}
Vec2I32 clamp_2i32(Rng2I32 r, Vec2I32 v)               {v.x = Clamp(r.min.x, v.x, r.max.x); v.y = Clamp(r.min.y, v.y, r.max.y); return v;}

Rng2I64 rng_2i64(Vec2I64 min, Vec2I64 max)             {Rng2I64 r = {min, max}; return r;}
Rng2I64 shift_2i64(Rng2I64 r, Vec2I64 x)               {r.min = add_2i64(r.min, x); r.max = add_2i64(r.max, x); return r;}
Rng2I64 pad_2i64(Rng2I64 r, i64 x)                     {Vec2I64 xv = {x, x}; r.min = sub_2i64(r.min, xv); r.max = add_2i64(r.max, xv); return r;}
Vec2I64 center_2i64(Rng2I64 r)                         {Vec2I64 c = {(r.min.x+r.max.x)/2, (r.min.y+r.max.y)/2}; return c;}
bool contains_2i64(Rng2I64 r, Vec2I64 x)                {bool c = (r.min.x <= x.x && x.x < r.max.x && r.min.y <= x.y && x.y < r.max.y); return c;}
Vec2I64 dim_2i64(Rng2I64 r)                            {Vec2I64 dim = {((r.max.x > r.min.x) ? (r.max.x - r.min.x) : 0), ((r.max.y > r.min.y) ? (r.max.y - r.min.y) : 0)}; return dim;}
Rng2I64 union_2i64(Rng2I64 a, Rng2I64 b)               {Rng2I64 c; c.p0.x = Min(a.min.x, b.min.x); c.p0.y = Min(a.min.y, b.min.y); c.p1.x = Max(a.max.x, b.max.x); c.p1.y = Max(a.max.y, b.max.y); return c;}
Rng2I64 intersect_2i64(Rng2I64 a, Rng2I64 b)           {Rng2I64 c; c.p0.x = Max(a.min.x, b.min.x); c.p0.y = Max(a.min.y, b.min.y); c.p1.x = Min(a.max.x, b.max.x); c.p1.y = Min(a.max.y, b.max.y); return c;}
Vec2I64 clamp_2i64(Rng2I64 r, Vec2I64 v)               {v.x = Clamp(r.min.x, v.x, r.max.x); v.y = Clamp(r.min.y, v.y, r.max.y); return v;}

Rng2F32 rng_2f32(Vec2F32 min, Vec2F32 max)             {Rng2F32 r = {min, max}; return r;}
Vec2F32 center_2f32(Rng2F32 r)                         {Vec2F32 c = {(r.min.x+r.max.x)/2, (r.min.y+r.max.y)/2}; return c;}
bool contains_2f32(Rng2F32 r, Vec2F32 x)                {bool c = (r.min.x <= x.x && x.x < r.max.x && r.min.y <= x.y && x.y < r.max.y); return c;}
Vec2F32 dim_2f32(Rng2F32 r)                            {Vec2F32 dim = {((r.max.x > r.min.x) ? (r.max.x - r.min.x) : 0), ((r.max.y > r.min.y) ? (r.max.y - r.min.y) : 0)}; return dim;}
Rng2F32 union_2f32(Rng2F32 a, Rng2F32 b)               {Rng2F32 c; c.p0.x = Min(a.min.x, b.min.x); c.p0.y = Min(a.min.y, b.min.y); c.p1.x = Max(a.max.x, b.max.x); c.p1.y = Max(a.max.y, b.max.y); return c;}
Rng2F32 intersect_2f32(Rng2F32 a, Rng2F32 b)           {Rng2F32 c; c.p0.x = Max(a.min.x, b.min.x); c.p0.y = Max(a.min.y, b.min.y); c.p1.x = Min(a.max.x, b.max.x); c.p1.y = Min(a.max.y, b.max.y); return c;}
Vec2F32 clamp_2f32(Rng2F32 r, Vec2F32 v)               {v.x = Clamp(r.min.x, v.x, r.max.x); v.y = Clamp(r.min.y, v.y, r.max.y); return v;}

/////////////
// Rgba stuff

u32 u32_from_rgba(Vec4F32 rgba)
{
	u32 result = 0;
	result |= ((u32)((u8)(rgba.x*255.f))) << 24;
	result |= ((u32)((u8)(rgba.y*255.f))) << 16;
	result |= ((u32)((u8)(rgba.z*255.f))) <<  8;
	result |= ((u32)((u8)(rgba.w*255.f))) <<  0;
	return result;
}

Vec4F32 rgba_from_u32(u32 hex)
{
	Vec4F32 result = v4f32(((hex&0xff000000)>>24)/255.f,
			((hex&0x00ff0000)>>16)/255.f,
			((hex&0x0000ff00)>> 8)/255.f,
			((hex&0x000000ff)>> 0)/255.f);
	return result;
}
