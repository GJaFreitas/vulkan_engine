struct VSOut
{
    float4 pos   : SV_Position;
    float4 color : COLOR0;
};

[shader("vertex")]
VSOut vertMain(uint vertex_id : SV_VertexID)
{
    // Fullscreen / test triangle
    float2 positions[3] = {
        float2( 0.0, -0.5),
        float2( 0.5,  0.5),
        float2(-0.5,  0.5)
    };

    VSOut out;
    out.pos   = float4(positions[vertex_id], 0.0, 1.0);
    out.color = float4(0.2, 0.7, 1.0, 1.0);
    return out;
}

[shader("fragment")]
float4 fragMain(VSOut in) : SV_Target
{
    return in.color;
}
