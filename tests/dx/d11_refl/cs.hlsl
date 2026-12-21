// Phase 58b: a compute shader for D3DReflect - the thread group size, structured and raw buffers, UAVs, groupshared
// memory, a barrier, an interlocked operation, a typed UAV store
struct Particle
{
    float3 pos;
    float life;
    uint id;
};

cbuffer cbSim : register(b0)
{
    uint n;
    float dt;
    float2 gravity;
};

StructuredBuffer<Particle> inParts : register(t0);
ByteAddressBuffer raw : register(t1);
RWStructuredBuffer<Particle> outParts : register(u0);
RWTexture2D<float4> img : register(u1);
RWByteAddressBuffer counter : register(u2);

groupshared float sh[64];

[numthreads(8, 4, 2)]
void cs_main(uint3 id : SV_DispatchThreadID, uint gi : SV_GroupIndex)
{
    sh[gi] = asfloat(raw.Load(gi * 4));
    GroupMemoryBarrierWithGroupSync();
    if (id.x < n)
    {
        Particle p = inParts[id.x];
        p.pos += float3(gravity, 0) * dt * sh[63 - gi];
        p.life -= dt;
        outParts[id.x] = p;
        uint old;
        counter.InterlockedAdd(0, 1, old);
        img[id.xy] = float4(p.pos, p.life);
    }
}
