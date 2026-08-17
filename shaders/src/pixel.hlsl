#include "IO.hlsl"

float4 main(VS_OUTPUT input) : SV_Target
{
    return float4(input.color, 1.0);
}
