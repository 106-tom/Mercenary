#include "fullscreen_quad.hlsli"
#include "noise.hlsli"
#include "scene_constant_buffer.hlsli"

cbuffer FOG_CONSTANT_BUFFER : register(b4)
{
	float4 fog_color;
	float fog_density;
	float fog_height_falloff;
	float start_distance;
	float fog_cutoff_distance;
	float time_scale;
	float seed_scale;
};

#define POINT 0
#define LINEAR 1
#define ANISOTROPIC 2
#define LINEAR_BORDER_BLACK 3
#define LINEAR_BORDER_CLAMP 4
SamplerState sampler_states[5] : register(s0);
Texture2D texture_maps[4] : register(t0);

// 大気中の散乱粒子の密度が高さによって減衰する」ことを考慮した数式
float fog_density_distribution(float3 d/*ray path*/, float3 o/*camera position*/, float b/*global density*/, float c/*height falloff*/)
{
	//  d	レイの方向と長さ（v - o）＝ワールド位置 - カメラ位置
	//  o.y	カメラの高さ（地面からの高さ）
	//	d.y	レイの「Y方向への伸び」＝上に向かってる？下に向かってる？
	//	b	フォグのグローバル密度（どれくらい濃い霧か）
	//	c	高さによる減衰係数（高いほど、上空に行くにつれて薄くなる）
	
	// https://developer.download.nvidia.com/presentations/2007/D3DTutorial_Crytek.pdf page.17-18
	float f = 0; // fog density distribution
	f = b * exp(-c * o.y) * length(d) * (1.0 - exp(-c * d.y)) / (c * d.y);
	return exp(-max(0, f));
}

float4 main(VS_OUT pin) : SV_TARGET
{
	// 深度値取得
	float depth = texture_maps[0].Sample(sampler_states[LINEAR_BORDER_CLAMP], pin.texcoord).x;

	float4 position;
	// texture space to ndc
	position.x = pin.texcoord.x * +2 - 1;
	position.y = pin.texcoord.y * -2 + 1;
	position.z = depth;
	position.w = 1;

	// ndc to world space
	position = mul(position, inverse_view_projection);
	position = position / position.w;

	float3 v = position.xyz;
	float3 o = camera_position.xyz;

	// 視線ベクトル（カメラ → ピクセル）取得
	float3 d = v - o; // ray path
	const float b = fog_density;
	const float c = fog_height_falloff;
	float f = fog_density_distribution(d/*ray path*/, o/*camera position*/, b/*global density*/, c/*height falloff*/);

#if 1
	const float distance = length(d);

	// start_distance : Distance from the camera that the fog will start.
	f = lerp(f, 1, smoothstep(start_distance, 0, distance));

	// fog_cutoff_distance : Scene elements past this distance will not have fog applied. This is useful for excluding skyboxes that already have fog baked into them.
	f = lerp(f, 1.0, 1.0 - exp(-0.1 * max(0.0, distance - fog_cutoff_distance)));
#endif

	float3 color = fog_color.rgb;
	float fog_intensity = fog_color.w;

	float t = time * time_scale;
	float3 p = position.xyz * seed_scale;
	color *= fbm(p + normalize(float3(1.0, -0.05, 0.5)/*wind velocity*/) * t);

	color = lerp(color, 0, f);
	return float4(color * fog_intensity, 1);
}

