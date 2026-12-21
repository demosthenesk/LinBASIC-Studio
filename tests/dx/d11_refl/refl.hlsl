// Phase 58b: a shader for D3DReflect - constant buffers of structs, arrays, matrices (row and column major), a
// default value, unused members; textures of several kinds, samplers, a typed buffer; a vertex input with a system
// value, outputs with masks; a pixel shader with two targets and the depth
struct Light
{
    float3 dir;
    float intensity;
    float4 color;
};

struct Material
{
    float4x4 world;
    float3x3 normalMat;
    float shininess;
    int flags[2];
};

cbuffer cbFrame : register(b0)
{
    float4x4 viewProj;
    float3 eye;
    float time;
    Light lights[3];
    bool enabled;
    uint count;
    float2 offs = float2(1.5, -2.0);
    float unusedF;
};

cbuffer cbObject : register(b2)
{
    Material mat;
    row_major float2x3 rm;
    float arr[4];
    int4 iv;
};

Texture2D tex0 : register(t0);
Texture2D<float> tex1 : register(t3);
Texture2DArray texArr : register(t1);
TextureCube cube : register(t2);
Texture2DMS<float4, 4> texms : register(t4);
Buffer<uint> buf : register(t5);
SamplerState samp0 : register(s0);
SamplerComparisonState sampc : register(s2);

struct VSIn
{
    float3 pos : POSITION;
    float3 n : NORMAL;
    float2 uv : TEXCOORD0;
    float4 c : COLOR1;
    uint vid : SV_VertexID;
};

struct PSIn
{
    float4 pos : SV_Position;
    float3 n : NORMAL;
    float2 uv : TEXCOORD0;
    nointerpolation uint id : BLENDINDICES;
    float4 c : COLOR1;
};

struct PSOut
{
    float4 c0 : SV_Target0;
    float4 c1 : SV_Target1;
    float depth : SV_Depth;
};

PSIn vs_main(VSIn i)
{
    PSIn o;
    float4 w = mul(float4(i.pos, 1.0), mat.world);
    o.pos = mul(w, viewProj);
    o.n = mul(i.n, mat.normalMat) + mul(float3(1, 2, 3), rm).xyy * arr[i.vid & 3];
    o.uv = i.uv + offs * time;
    o.id = i.vid + (uint)iv.x + (uint)mat.flags[1];
    o.c = i.c * mat.shininess;
    return o;
}

PSOut ps_main(PSIn i, bool front : SV_IsFrontFace)
{
    PSOut o;
    float4 c = tex0.Sample(samp0, i.uv) + tex1.Sample(samp0, i.uv);
    c += texArr.Sample(samp0, float3(i.uv, 1));
    c += cube.Sample(samp0, i.n);
    c += texms.Load(int2(i.pos.xy), 2);
    c.x += tex1.SampleCmp(sampc, i.uv, 0.5);
    c.y += (float)buf.Load(i.id);
    float3 l = 0;
    for (uint k = 0; k < count; k++)
        l += max(0, dot(i.n, lights[k].dir)) * lights[k].color.rgb * lights[k].intensity;
    o.c0 = enabled ? c * float4(l, 1) : i.c;
    o.c1 = front ? float4(eye, 1) : 0;
    o.depth = i.pos.z * 0.5;
    return o;
}
