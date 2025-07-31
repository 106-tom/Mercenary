#include "fullscreen_quad.hlsli"

Texture2D scene_map : register(t0);
SamplerState linear_sampler_state : register(s1);

float4 main(VS_OUT pin) : SV_TARGET
{
	float2 scene_map_size;
	scene_map.GetDimensions(scene_map_size.x, scene_map_size.y);

	float4 color = scene_map.Sample(linear_sampler_state, pin.texcoord);
	
	// ü•Ó–ÅŒõˆ—
	float2 d = abs(pin.texcoord - 0.5f) * (vignette_intensity);

	// –ÅŒõ‚ğƒXƒNƒŠ[ƒ“‚É‡‚í‚·‚©‚Ç‚¤‚©
	d.x *= lerp(1.0f, scene_map_size.x / scene_map_size.y, 1.0f);

	// ‹÷‚Ì”Z‚³
	d = pow(saturate(d), 1.0f);
	float vignette_factor = pow(saturate(1.0f - dot(d, d)), vignette_smoothness);
	color.rgb *= lerp(vignette_color.rgb, (float3) 1.0f, vignette_factor);

	return color;
}