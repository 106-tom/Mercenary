#include "fullscreen_quad.hlsli"
#include "noise.hlsli"
#include "scene_constant_buffer.hlsli"

#define POINT 0
#define LINEAR 1
#define ANISOTROPIC 2
#define LINEAR_BORDER_BLACK 3
#define LINEAR_CLAMP 4
SamplerState sampler_states[5] : register(s0);
Texture2D texture_maps[4] : register(t0);

float4 main(VS_OUT pin) : SV_TARGET
{
	// HEAT_HAZE
	// https://godotshaders.com/shader/heat-haze-shader/
	const float4 color_balance = float4(0.735f, 0.287f, 0.137f, 20.000f);
	const float amplitude = 0.05f;
	const float depth_offset = 0.9f;

	const float scorching_heat = color_balance.w;
	float depth = max(0, texture_maps[1].Sample(sampler_states[LINEAR_CLAMP], pin.texcoord).r - depth_offset);

	const float freq = 0.2;
	float2 uv_r = pin.texcoord + float2(time * freq, 0.0);
	float2 uv_g = pin.texcoord + float2(-10.0, -time * freq);
	float2 offset = float2(
		sin(
			value_noise(uv_r * 8.0) * 0.2
			+ value_noise(uv_r * 16.0) * 0.2
			+ value_noise(uv_r * 32.0) * 0.2
			+ value_noise(uv_r * 64.0) * 0.2
			+ value_noise(uv_r * 128.0) * 0.2
		) - 0.5
		, sin(
			value_noise(uv_g * 8.0) * 0.2
			+ value_noise(uv_g * 16.0) * 0.2
			+ value_noise(uv_g * 32.0) * 0.2
			+ value_noise(uv_g * 64.0) * 0.2
			+ value_noise(uv_g * 128.0) * 0.2
		) - 0.5
	) * (depth * amplitude * (scorching_heat * 0.1));
	float4 color = texture_maps[0].Sample(sampler_states[LINEAR_CLAMP], pin.texcoord + offset);
	float alpha = color.a;

	// FOG
	float3 fog_color = texture_maps[2].Sample(sampler_states[LINEAR_BORDER_BLACK], pin.texcoord + offset).rgb;
	color.rgb += fog_color;

#if 1
	// Gamma process
	const float gamma = 2.2;
	color.rgb = pow(color.rgb, 1.0 / gamma);
#endif
	
	return float4(color.rgb, alpha);
}
