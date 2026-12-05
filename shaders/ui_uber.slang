#include "common.slang"

[[vk::push_constant]]
UIRootConstants pc;

struct VSOut
{
    float4 pos              : SV_Position;
    float2 uv               : TEXCOORD0;
    float2 sample_pos       : TEXCOORD1;
    float2 rect_half_size   : TEXCOORD2;
    float4 color            : COLOR0;
    nointerpolation float4 corner_radii     : TEXCOORD3;
    nointerpolation float  border_thickness : TEXCOORD4;
    nointerpolation float  edge_softness    : TEXCOORD5;
    nointerpolation u32    tex_id           : TEXCOORD6;
    nointerpolation u32    sampler_id       : TEXCOORD7;
    nointerpolation u32    flags            : TEXCOORD8;
};

[shader("vertex")]
VSOut vertMain(u32 vertex_id : SV_VertexID, u32 instance_id : SV_InstanceID)
{
    R_Rect2DInst inst = pc.instance_addr[instance_id];

    // 4-vertex TRIANGLE_STRIP: 0=(0,0) TL, 1=(0,1) BL, 2=(1,0) TR, 3=(1,1) BR
    float2 corner = float2((vertex_id >> 1) & 1, vertex_id & 1);

    // Expand quad outward by edge_softness so AA / drop shadows aren't clipped
    float  softness = max(inst.edge_softness, 1.0);
    float2 pad      = float2(softness, softness);
    float2 p0       = inst.dst_p0 - pad;
    float2 p1       = inst.dst_p1 + pad;
    float2 pos_px   = lerp(p0, p1, corner);

    // UVs in unpadded [dst_p0, dst_p1] space
    float2 rect_size = max(inst.dst_p1 - inst.dst_p0, float2(0.0001, 0.0001));
    float2 uv_t      = (pos_px - inst.dst_p0) / rect_size;
    float2 uv        = lerp(inst.src_p0, inst.src_p1, uv_t);

    // Pixel -> Vulkan NDC
    float2 ndc = (pos_px / pc.viewport_size) * 2.0 - 1.0;

    float2 rect_center    = 0.5 * (inst.dst_p0 + inst.dst_p1);
    float2 rect_half_size = 0.5 * (inst.dst_p1 - inst.dst_p0);

    VSOut out;
    out.pos              = float4(ndc, 0.0, 1.0);
    out.uv               = uv;
    out.sample_pos       = pos_px - rect_center;
    out.rect_half_size   = rect_half_size;
    out.color            = unpackRGBA8(inst.colors[vertex_id]);
    out.corner_radii     = float4(inst.corner_radii[0], inst.corner_radii[1], inst.corner_radii[2], inst.corner_radii[3]);
    out.border_thickness = inst.border_thickness;
    out.edge_softness    = inst.edge_softness;
    out.tex_id           = inst.tex_id;
    out.sampler_id       = inst.sampler_id;
    out.flags            = inst.flags;
    return out;
}

float rounded_rect_sdf(float2 p, float2 half_size, float r)
{
    float2 q = abs(p) - half_size + r;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

[shader("fragment")]
float4 fragMain(VSOut in) : SV_Target
{
    // TODO: Branch on (in.flags & R_RECT2D_FLAG_SLUG_TEXT) != 0 when Slug buffers are wired up

    // 1. Quadrant corner radius: [0]=TL, [1]=BL, [2]=TR, [3]=BR
    float r = (in.sample_pos.x > 0.0)
        ? ((in.sample_pos.y > 0.0) ? in.corner_radii.w : in.corner_radii.z)
        : ((in.sample_pos.y > 0.0) ? in.corner_radii.y : in.corner_radii.x);

    r = min(r, min(in.rect_half_size.x, in.rect_half_size.y));

    // 2. Outer SDF coverage (crisp AA or soft drop shadow)
    float dist        = rounded_rect_sdf(in.sample_pos, in.rect_half_size, r);
    float softness    = max(in.edge_softness, 0.75);
    float outer_alpha = 1.0 - smoothstep(-softness, softness, dist);

    // 3. Optional hollow border ring
    float border_alpha = 1.0;
    if (in.border_thickness > 0.0)
    {
        float inner_dist = dist + in.border_thickness;
        border_alpha = smoothstep(-softness, softness, inner_dist);
    }

    // 4. Global bindless texture lookup (returns white if tex_id == R_TEX_ID_NONE)
    float4 tex_color = sampleGlobalTexture(in.tex_id, in.sampler_id, in.uv);

    // 5. Premultiplied alpha output
    float4 out_color = in.color * tex_color;
    out_color *= (outer_alpha * border_alpha);
    return out_color;
}
