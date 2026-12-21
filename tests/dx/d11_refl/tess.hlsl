// Phase 58b: D3DReflect of a hull and a domain shader (patch constants, the tessellator)
struct VSOut
{
    float3 pos : POSITION;
};

struct HSConst
{
    float edges[3] : SV_TessFactor;
    float inside : SV_InsideTessFactor;
    float3 extra : EXTRA;
};

struct HSOut
{
    float3 pos : POSITION;
};

cbuffer cbT : register(b0)
{
    float tess;
};

HSConst hs_const(InputPatch<VSOut, 3> p)
{
    HSConst c;
    c.edges[0] = c.edges[1] = c.edges[2] = tess;
    c.inside = tess;
    c.extra = p[0].pos;
    return c;
}

[domain("tri")]
[partitioning("fractional_odd")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(3)]
[patchconstantfunc("hs_const")]
HSOut hs_main(InputPatch<VSOut, 3> p, uint i : SV_OutputControlPointID)
{
    HSOut o;
    o.pos = p[i].pos;
    return o;
}

[domain("tri")]
float4 ds_main(HSConst c, float3 bc : SV_DomainLocation, const OutputPatch<HSOut, 3> p) : SV_Position
{
    return float4(p[0].pos * bc.x + p[1].pos * bc.y + p[2].pos * bc.z + c.extra, 1);
}
