glslc -x hlsl -fshader-stage=vertex -fentry-point=main vertex.hlsl -o vert.spv
glslc -x hlsl -fshader-stage=fragment -fentry-point=main pixel.hlsl -o frag.spv
