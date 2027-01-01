#pragma once

#define GLOBAL_SAMPLER_LINEAR_REPEAT 0
#define GLOBAL_SAMPLER_LINEAR_CLAMP  1
#define GLOBAL_SAMPLER_NEAREST_CLAMP 2
#define GLOBAL_SAMPLER_COUNT         3

#define R_TEX_ID_NONE                0xFFFFFFFFu

#ifdef __SLANG__
	typedef uint     u32;
	typedef uint64_t u64;
	typedef float    f32;

	#define BDA_PTR(Type)       Type*
	#define SHARED_STRUCT(name) struct name
#else
	#include "base_core.h"
	#include "base_math.h"

	typedef Vec2F32    float2;
	typedef Vec3F32    float3;
	typedef Vec4F32    float4;
	typedef Mat2x2F32  float2x2;
	typedef Mat3x3F32  float3x3;
	typedef Mat4x4F32  float4x4;

	#define BDA_PTR(Type)       u64
	#define SHARED_STRUCT(name) typedef struct name name; struct name
#endif

// =========================================================================
// 2D UI & SLUG TEXT STRUCTURES
// =========================================================================

#define R_RECT2D_FLAG_SLUG_TEXT (1u << 0)

SHARED_STRUCT(R_Rect2DInst)
{
	float2 dst_p0;           // Top-left screen position (px)
	float2 dst_p1;           // Bottom-right screen position (px)
	float2 src_p0;           // Top-left UV (or Slug em-space min)
	float2 src_p1;           // Bottom-right UV (or Slug em-space max)
	u32    colors[4];        // Packed RGBA8 (0xAABBGGRR): [0]=TL, [1]=BL, [2]=TR, [3]=BR
	f32    corner_radii[4];  // Per-corner radius (px)
	f32    border_thickness; // 0.0 = filled box, >0.0 = hollow border ring
	f32    edge_softness;    // AA blur (~1.0px) or drop shadow radius (12.0px+)
	u32    tex_id;           // Bindless texture slot (R_TEX_ID_NONE = solid color)
	u32    sampler_id;       // Bindless sampler slot
	u32    flags;            // R_RECT2D_FLAG_*
};

SHARED_STRUCT(SlugCurve)
{
	float2 p0;
	float2 p1;
	float2 p2;
};

SHARED_STRUCT(SlugGlyph)
{
	u32    curve_offset;
	u32    curve_count;
	float2 em_min;
	float2 em_max;
	f32    advance;
};

SHARED_STRUCT(UIRootConstants)
{
	BDA_PTR(R_Rect2DInst) instance_addr;
	BDA_PTR(SlugCurve)    slug_curve_addr;
	u64                   slug_band_addr;
	float2                viewport_size;
};

#ifndef __SLANG__
StaticAssert(sizeof(UIRootConstants) <= 128);
#endif
