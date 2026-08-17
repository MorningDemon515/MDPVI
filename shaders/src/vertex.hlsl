#include "IO.hlsl"

VS_OUTPUT main(VS_INPUT input, uint vertexID : SV_VertexID)
{
    VS_OUTPUT output;

    output.position = float4(input.position, 1.0);
    output.color = input.color;

    return output;
}

