cbuffer SCENE_CONSTANT_BUFFER : register(b1)
{
    row_major float4x4 view;            // ビュー行列
    row_major float4x4 projection;      // プロジェクション行列
    row_major float4x4 view_projection; // ビュープロジェクション行列

    row_major float4x4 inverse_projection;       // 逆プロジェクション行列
    row_major float4x4 inverse_view_projection;  // 逆ビュープロジェクション行列

    float4 camera_position; // カメラの位置
    float4 light_direction; // 平行光源の向き
    float4 light_color;     // 平行光源の色

    float time;
    float cloud_time;

    float2 dummy;
};