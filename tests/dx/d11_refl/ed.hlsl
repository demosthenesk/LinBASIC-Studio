// Phase 58b: D3DReflect of a pixel shader with [earlydepthstencil] (GetRequiresFlags), and one for feature level 9 and
// shader model 4.1 (GetMinFeatureLevel)
Texture2D t : register(t0);
SamplerState s : register(s0);

[earlydepthstencil]
float4 ps_main(float4 p : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
    return t.Sample(s, uv);
}

float4 ps_low(float4 p : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
    return t.Sample(s, uv) * 2;
}
