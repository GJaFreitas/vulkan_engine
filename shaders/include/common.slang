#pragma once

#include "gpu_types.h"

static const float PI = 3.14159265359;

// ============================================================================
// GLOBAL BINDLESS HEAP (Set 0)
// ============================================================================
[[vk::binding(0, 0)]] Texture2D    g_textures[];
[[vk::binding(1, 0)]] SamplerState g_samplers[];

// Safely sample a bindless texture or return solid white when tex_idx == R_TEX_ID_NONE
float4 sampleGlobalTexture(u32 tex_idx, u32 sampler_idx, float2 uv)
{
    if (tex_idx == R_TEX_ID_NONE)
    {
        return float4(1.0, 1.0, 1.0, 1.0);
    }

    Texture2D    tex  = g_textures[NonUniformResourceIndex(tex_idx)];
    SamplerState samp = g_samplers[NonUniformResourceIndex(sampler_idx)];
    return tex.Sample(samp, uv);
}

float4 unpackRGBA8(u32 hex)
{
    return float4(
        float((hex >> 24) & 0xFFu),
        float((hex >> 16) & 0xFFu),
        float((hex >>  8) & 0xFFu),
        float((hex >>  0) & 0xFFu)
    ) * (1.0 / 255.0);
}
