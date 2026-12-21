// Phase 58b: a geometry shader for D3DReflect - its input primitive, output topology and vertex count
cbuffer cbGS : register(b1)
{
    float4x4 proj;
    float size;
};

struct GSIn
{
    float4 pos : POSITION;
    float4 color : COLOR;
};

struct GSOut
{
    float4 pos : SV_Position;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
};

[maxvertexcount(4)]
void gs_main(point GSIn p[1], uint prim : SV_PrimitiveID, inout TriangleStream<GSOut> s)
{
    GSOut o;
    o.color = p[0].color * (prim & 1);
    for (int i = 0; i < 4; i++)
    {
        float2 c = float2(i & 1, i >> 1);
        o.pos = mul(p[0].pos + float4((c - 0.5) * size, 0, 0), proj);
        o.uv = c;
        s.Append(o);
    }
    s.RestartStrip();
}
