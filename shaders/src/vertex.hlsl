#include "IO.hlsl"

cbuffer Buffer_0_s : register(b0) {
    float4x4 transform;
};

VS_OUTPUT main(VS_INPUT input, uint vertexID : SV_VertexID)
{
    VS_OUTPUT output;

    output.position = mul(transform, float4(input.position, 1.0));
    output.color = input.color;
    output.texCoords = input.texCoords;

    return output;
}

