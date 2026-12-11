struct VSInput {
    float3 inPosition;
    float2 inTexCoord;
};

struct UniformBuffer {
    float4x4 view;
    float4x4 proj;
};

struct PushConstants {
    float4x4 model;
    uint32_t lightLevel;
};

struct VSOutput {
    float4 pos : SV_Position;
    float2 fragTexCoord;
};

[[vk::binding(0, 0)]] ConstantBuffer<UniformBuffer> ubo;
[[vk::push_constant]] PushConstants objectInfo;
[[vk::binding(0, 1)]] Sampler2D texture;

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;
    output.pos = mul(ubo.proj, mul(ubo.view, mul(objectInfo.model, float4(input.inPosition, 1.0))));
    output.fragTexCoord = input.inTexCoord;

    return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_Target
{
    return texture.Sample(vertIn.fragTexCoord) * max(objectInfo.lightLevel / 15.0, 0.02);
}