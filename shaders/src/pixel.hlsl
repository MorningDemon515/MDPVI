#include "IO.hlsl"

Texture2D tex : register(t1);
SamplerState samp : register(s1);

float4 main(VS_OUTPUT input) : SV_Target
{
    float4 texColor = tex.Sample(samp, input.texCoords);
    
    return float4(texColor.rgb, 1.0);
}
