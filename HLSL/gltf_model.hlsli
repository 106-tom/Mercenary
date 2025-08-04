#include "scene_constant_buffer.hlsli"
#include "shadow.hlsli"

struct VS_IN
{
    float4 position : POSITION;
    float4 normal : NORMAL;
    float4 tangent : TANGENT;
    float2 texcoord : TEXCOORD;
    uint4 joints : JOINTS;
    float4 weights : WEIGHTS;
};

struct INSTANCING_VS_IN
{
    float4 position : POSITION;
    float4 normal   : NORMAL;
    float4 tangent  : TANGENT;
    float2 texcoord : TEXCOORD;
    uint4  joints   : JOINTS;
    float4 weights  : WEIGHTS;

    float4 world0 : WORLD_MATRIX0;
    float4 world1 : WORLD_MATRIX1;
    float4 world2 : WORLD_MATRIX2;
    float4 world3 : WORLD_MATRIX3;

    int4   skin_data0 : SKIN_DATA0;
    int4   skin_data1 : SKIN_DATA1;
};

struct VS_OUT
{
    float4 position : SV_POSITION;
    float4 w_position : POSITION;
    float4 w_normal : NORMAL;
    float4 w_tangent : TANGENT;
    float2 texcoord : TEXCOORD;
    float3 shadow_texcoord[shadow_buffer_size] : TEXCOORD1;
};

struct PS_OUT
{
    float4 color : SV_TARGET0;
    float4 position : SV_TARGET1;
    float4 normal : SV_TARGET2;
};

cbuffer primitive_constant_buffer : register(b0)
{
    row_major float4x4 world;
    int  material;
    bool has_tangent;
    int  skin;
    int  pad;
};

static const uint PRIMITIVE_MAX_JOINTS = 512;
cbuffer primitive_joint_constant : register(b1)
{
    row_major float4x4 joint_matrices[PRIMITIVE_MAX_JOINTS];
};