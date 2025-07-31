#include "gltf_model.hlsli"

StructuredBuffer<float4x4> matrices_textures : register(t40);

VS_OUT main(INSTANCING_VS_IN vin, uint vertex_id : SV_VertexID)
{
    float sigma = vin.tangent.w;

    int2x4 skin;
    skin._11_12_13_14 = vin.skin_data0;
    skin._21_22_23_24 = vin.skin_data1;

    if (skin[0].x > -1)
    {
        int mesh_data = skin[0].z;
        int frame_time = skin[0].y;
        int max_joint = skin[0].w;
        int max_animation = skin[1].x;
        int offset = mesh_data + (frame_time * max_joint) + max_animation;

        float4x4 matrices[4] =
        {
            matrices_textures[offset + vin.joints.x],
            matrices_textures[offset + vin.joints.y],
            matrices_textures[offset + vin.joints.z],
            matrices_textures[offset + vin.joints.w]
        };

        float4x4 skin_matrix =
            vin.weights.x * matrices[0] +
            vin.weights.y * matrices[1] +
            vin.weights.z * matrices[2] +
            vin.weights.w * matrices[3];

        vin.position = mul(float4(vin.position.xyz, 1), skin_matrix);
        vin.normal = normalize(mul(float4(vin.normal.xyz, 0), skin_matrix));
        vin.tangent = normalize(mul(float4(vin.tangent.xyz, 0), skin_matrix));
    }

    float4x4 world_matrix;
    world_matrix._11_12_13_14 = vin.world0;
    world_matrix._21_22_23_24 = vin.world1;
    world_matrix._31_32_33_34 = vin.world2;
    world_matrix._41_42_43_44 = vin.world3;
    world_matrix = mul(world, world_matrix);

    VS_OUT vout;
    vin.position.w = 1;
    vout.position = mul(vin.position, mul(world_matrix, view_projection));
    vout.w_position = mul(vin.position, world_matrix);

    vin.normal.w = 0;
    vout.w_normal = normalize(mul(vin.normal, world_matrix));

    vin.tangent.w = 0;
    vout.w_tangent = normalize(mul(vin.tangent, world_matrix));
    vout.w_tangent.w = sigma;

    vout.texcoord = vin.texcoord;

#if 1
    // シャドウマップ用のパラメーター計算
    {
        // シャドウマップ用のパラメーター計算
        for (int index = 0; index < shadow_buffer_size; ++index)
        {
            // ライトから見たNDC座標を算出
            float4 wvp_pos = mul(vin.position, mul(world_matrix, light_view_projection[index]));
            // NDC座標からUV座標を算出する
            wvp_pos /= wvp_pos.w;
            wvp_pos.y = -wvp_pos.y;
            wvp_pos.xy = 0.5f * wvp_pos.xy + 0.5f;
            vout.shadow_texcoord[index] = wvp_pos.xyz;
        }
    }
#endif

    return vout;
}
