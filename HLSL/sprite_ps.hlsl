#include "sprite.hlsli"
Texture2D color_map : register(t0); 
SamplerState point_sampler_state : register(s0); // テクスチャのピクセルに最も近いテクスチャ座標の値をサンプリングする
SamplerState linear_sampler_state : register(s1); // テクスチャ座標の周囲のピクセルをサンプリングして、平均化された値を計算する
SamplerState anisotropic_sampler_state : register(s2); // 異方性フィルタリングを適用できる

float4 main(VS_OUT pin) : SV_TARGET
{
    return color_map.Sample(point_sampler_state, pin.texcoord) * pin.color;
}