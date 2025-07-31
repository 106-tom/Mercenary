#pragma once

#include <directxmath.h>
#include <d3d11.h>
#include <wrl.h>
#include <memory>
#include "fullscreen_quad.h"

#define HIGH_FREQ_WORLEY_DIMENSIONS 32
#define HIGH_FREQ_WORLEY_NUMTHREADS 8
#define LOW_FREQ_PERLIN_WORLEY_DIMENSIONS 128
#define LOW_FREQ_PERLIN_WORLEY_NUMTHREADS 8

using float2 = DirectX::XMFLOAT2;
using float3 = DirectX::XMFLOAT3;
using float4 = DirectX::XMFLOAT4;
struct cloudscapes_constants
{
	float2 wind_direction = float2(1.0f, 0.0f);
	float2 cloud_altitudes_min_max = float2(6001500.0f, 6004000.0f); // highest and lowest altitudes at which clouds are distributed

	float wind_speed = 1.0f; // [0.0, 20.0]

	float density_scale = 0.05f; // [0.01, 0.2]
	float cloud_coverage_scale = 0.2f; // [0.1, 1.0]
	float rain_cloud_absorption_scale = 0.5;
	float cloud_type_scale = 1.0f;

	float earth_radius = 6000000.0f; // earth radius
	float horizon_distance_scale = 0.02f;
	float low_frequency_perlin_worley_sampling_scale = 0.00008f;
	float high_frequency_worley_sampling_scale = 0.001f;
	float cloud_density_long_distance_scale = 18.0;
	int enable_powdered_sugar_efffect = false;

	int ray_marching_steps = 96;
	int auto_ray_marching_steps = false;

};

class cloudscapes
{
public:
	cloudscapes(ID3D11Device* device, const char* filename/*weather map*/);
	virtual ~cloudscapes() = default;

	void blit(ID3D11DeviceContext* immediate_context);

	cloudscapes_constants constant_data;

private:
	Microsoft::WRL::ComPtr<ID3D11PixelShader> cloudscapes_ps;

	Microsoft::WRL::ComPtr<ID3D11ComputeShader> low_freq_perlin_worley_cs;
	Microsoft::WRL::ComPtr<ID3D11ComputeShader> high_freq_worley_cs;

	/*
		low_frequency_perlin_worley_texture
		r channel is perln-worley noise, gba channels are worley noise at increasing frequencies
	*/
	Microsoft::WRL::ComPtr<ID3D11Texture3D> low_freq_perlin_worley_texture3d;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> low_freq_perlin_worley_shader_resource_view;
	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> low_freq_perlin_worley_unordered_access_view;
	/*
		low_frequency_perlin_worley_texture
		rgb channels are worley noise at increasing frequencies
	*/
	Microsoft::WRL::ComPtr<ID3D11Texture3D> high_freq_worley_texture3d;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> high_freq_worley_shader_resource_view;
	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> high_freq_worley_unordered_access_view;
	/*
		weather_texture
		- cloud coverage(r channel): the precentage of cloud coverage in the sky
		- precipitation(g channel): the chance that the cloud overhead will produce rain
		- cloud type(b channel): a value of 0.0 indicates stratus, 0.5 indicates stratocumulus, and 1.0 indicate cumulus cloud
	*/
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> weather_shader_resource_view;

#if 0
	// density-height functions 
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> gradient_cumulonimbus_shader_resource_view;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> gradient_cumulus_shader_resource_view;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> gradient_stratus_shader_resource_view;

	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> curl_noise_shader_resource_view;
#endif

	Microsoft::WRL::ComPtr<ID3D11Buffer> constant_buffer;

	std::unique_ptr<fullscreen_quad> fullscreen_quad;

};
