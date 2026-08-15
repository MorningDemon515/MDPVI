struct VSOutput {
    float4 Pos : SV_Position; 
    float3 Color : COLOR0;    
};

VSOutput main(uint vertexID : SV_VertexID)
{
    VSOutput output;

    float2 positions[3] = {
        float2( 0.0, -0.5),  
        float2( 0.5,  0.5),  
        float2(-0.5,  0.5)   
    };

    float3 colors[3] = {
        float3(1.0, 0.0, 0.0), 
        float3(0.0, 1.0, 0.0), 
        float3(0.0, 0.0, 1.0) 
    };

    output.Pos = float4(positions[vertexID], 0.0, 1.0);
    output.Color = colors[vertexID];

    return output;
}

