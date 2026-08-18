#ifndef IO_HLSL
#define IO_HLSL

struct VS_INPUT
{
     float3 position : POSITION0;
     float3 color : COLOR0; 
     float2 texCoords : TEXCOORD0;
};

struct VS_OUTPUT
{
     float4 position : SV_POSITION;
     float3 color : COLOR0;
     float2 texCoords : TEXCOORD0;
};

#endif
