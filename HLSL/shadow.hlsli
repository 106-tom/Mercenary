static const int shadow_buffer_size = 4; // シャドウマップの数

cbuffer shadow_map_constant_buffer : register(b10)
{
    row_major float4x4 light_view_projection[shadow_buffer_size]; // 光源からのビュープロジェクション行列
    float4 shadow_bias;
    float  shadow_attenuation;
    float3 shadow_dummy;
};