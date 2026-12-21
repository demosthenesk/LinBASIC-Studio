// Phase 58b: D3DReflect of a compute shader with doubles (GetRequiresFlags)
cbuffer c : register(b0)
{
    double k;
};

RWStructuredBuffer<double> o : register(u0);

[numthreads(4, 1, 1)]
void cs_main(uint3 id : SV_DispatchThreadID)
{
    o[id.x] = o[id.x] * k + 1.0;
}
