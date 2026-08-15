struct VSOutput {
    float4 Pos : SV_Position; 
    float3 Color : COLOR0;    
};

float4 main(VSOutput input) : SV_Target
{
    return float4(input.Color, 1.0);
}
