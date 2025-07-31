#include "cloudscapes.h"
#include "Graphics/Common/gpu_resource.h"

#include "System/Common/misc.h"

cloudscapes::cloudscapes(ID3D11Device* device, const char* filename/*weather map*/)
{
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> immediate_context;
	device->GetImmediateContext(immediate_context.GetAddressOf());

	HRESULT hr = S_OK;
	{
		D3D11_TEXTURE3D_DESC texture3d_desc = {};
		texture3d_desc.Width = LOW_FREQ_PERLIN_WORLEY_DIMENSIONS;
		texture3d_desc.Height = LOW_FREQ_PERLIN_WORLEY_DIMENSIONS;
		texture3d_desc.Depth = LOW_FREQ_PERLIN_WORLEY_DIMENSIONS;
		texture3d_desc.MipLevels = 0;
		texture3d_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // DXGI_FORMAT_R32G32B32A32_FLOAT DXGI_FORMAT_R16G16B16A16_FLOAT DXGI_FORMAT_R8G8B8A8_UNORM
		texture3d_desc.Usage = D3D11_USAGE_DEFAULT;
		texture3d_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_RENDER_TARGET;
		texture3d_desc.CPUAccessFlags = 0;
		texture3d_desc.MiscFlags = 0;
		texture3d_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
		hr = device->CreateTexture3D(&texture3d_desc, NULL, low_freq_perlin_worley_texture3d.GetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		D3D11_SHADER_RESOURCE_VIEW_DESC shader_resource_view_desc = {};
		shader_resource_view_desc.Format = texture3d_desc.Format;
		shader_resource_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE3D;
		shader_resource_view_desc.Texture3D.MipLevels = -1;
		shader_resource_view_desc.Texture3D.MostDetailedMip = 0;
		hr = device->CreateShaderResourceView(low_freq_perlin_worley_texture3d.Get(), &shader_resource_view_desc, low_freq_perlin_worley_shader_resource_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		D3D11_UNORDERED_ACCESS_VIEW_DESC unordered_access_view_desc = {};
		unordered_access_view_desc.Format = texture3d_desc.Format;
		unordered_access_view_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE3D;
		unordered_access_view_desc.Texture3D.MipSlice = 0;
		unordered_access_view_desc.Texture3D.FirstWSlice = 0;
		unordered_access_view_desc.Texture3D.WSize = -1;
		hr = device->CreateUnorderedAccessView(low_freq_perlin_worley_texture3d.Get(), &unordered_access_view_desc, low_freq_perlin_worley_unordered_access_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		gpu_resource::create_cs_from_cso(device, "low_freq_perlin_worley_cs.cso", low_freq_perlin_worley_cs.GetAddressOf());
		immediate_context->CSSetUnorderedAccessViews(0, 1, low_freq_perlin_worley_unordered_access_view.GetAddressOf(), NULL);
		immediate_context->CSSetShader(low_freq_perlin_worley_cs.Get(), NULL, 0);
		UINT thread_group_count = LOW_FREQ_PERLIN_WORLEY_DIMENSIONS / LOW_FREQ_PERLIN_WORLEY_NUMTHREADS;
		immediate_context->Dispatch(thread_group_count, thread_group_count, thread_group_count);

		immediate_context->GenerateMips(low_freq_perlin_worley_shader_resource_view.Get());
	}
	{
		D3D11_TEXTURE3D_DESC texture3d_desc = {};
		texture3d_desc.Width = HIGH_FREQ_WORLEY_DIMENSIONS;
		texture3d_desc.Height = HIGH_FREQ_WORLEY_DIMENSIONS;
		texture3d_desc.Depth = HIGH_FREQ_WORLEY_DIMENSIONS;
		texture3d_desc.MipLevels = 0;
		texture3d_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // DXGI_FORMAT_R32G32B32A32_FLOAT DXGI_FORMAT_R16G16B16A16_FLOAT DXGI_FORMAT_R8G8B8A8_UNORM
		texture3d_desc.Usage = D3D11_USAGE_DEFAULT;
		texture3d_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_RENDER_TARGET;
		texture3d_desc.CPUAccessFlags = 0;
		texture3d_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
		hr = device->CreateTexture3D(&texture3d_desc, NULL, high_freq_worley_texture3d.GetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		D3D11_SHADER_RESOURCE_VIEW_DESC shader_resource_view_desc = {};
		shader_resource_view_desc.Format = texture3d_desc.Format;
		shader_resource_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE3D;
		shader_resource_view_desc.Texture3D.MipLevels = -1;
		shader_resource_view_desc.Texture3D.MostDetailedMip = 0;
		hr = device->CreateShaderResourceView(high_freq_worley_texture3d.Get(), &shader_resource_view_desc, high_freq_worley_shader_resource_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		D3D11_UNORDERED_ACCESS_VIEW_DESC unordered_access_view_desc = {};
		unordered_access_view_desc.Format = texture3d_desc.Format;
		unordered_access_view_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE3D;
		unordered_access_view_desc.Texture3D.MipSlice = 0;
		unordered_access_view_desc.Texture3D.FirstWSlice = 0;
		unordered_access_view_desc.Texture3D.WSize = -1;
		hr = device->CreateUnorderedAccessView(high_freq_worley_texture3d.Get(), &unordered_access_view_desc, high_freq_worley_unordered_access_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		gpu_resource::create_cs_from_cso(device, "high_freq_worley_cs.cso", high_freq_worley_cs.GetAddressOf());
		immediate_context->CSSetUnorderedAccessViews(0, 1, high_freq_worley_unordered_access_view.GetAddressOf(), NULL);
		immediate_context->CSSetShader(high_freq_worley_cs.Get(), NULL, 0);
		UINT thread_group_count = HIGH_FREQ_WORLEY_DIMENSIONS / HIGH_FREQ_WORLEY_NUMTHREADS;
		immediate_context->Dispatch(thread_group_count, thread_group_count, thread_group_count);

		immediate_context->GenerateMips(high_freq_worley_shader_resource_view.Get());
	}

	gpu_resource::load_texture(device, filename, weather_shader_resource_view.GetAddressOf(), NULL);
#if 0
	load_texture_from_file(device, L"./textures/gradient_stratus.png", gradient_stratus_shader_resource_view.GetAddressOf(), NULL);
	load_texture_from_file(device, L"./textures/gradient_cumulus.png", gradient_cumulus_shader_resource_view.GetAddressOf(), NULL);
	load_texture_from_file(device, L"./textures/gradient_cumulonimbus.png", gradient_cumulonimbus_shader_resource_view.GetAddressOf(), NULL);
	load_texture_from_file(device, L"./textures/curl_noise.png", curl_noise_shader_resource_view.GetAddressOf(), NULL);
#endif
	gpu_resource::create_ps_from_cso(device, "cloudscapes_ps.cso", cloudscapes_ps.GetAddressOf());

	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> null_unordered_access_view;
	immediate_context->CSSetUnorderedAccessViews(0, 1, null_unordered_access_view.GetAddressOf(), NULL);

	fullscreen_quad = std::make_unique<decltype(fullscreen_quad)::element_type>(device);

	D3D11_BUFFER_DESC buffer_desc{};
	buffer_desc.ByteWidth = (sizeof(cloudscapes_constants) + 0x0f) & ~0x0f;
	buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	hr = device->CreateBuffer(&buffer_desc, NULL, constant_buffer.ReleaseAndGetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

}

void cloudscapes::blit(ID3D11DeviceContext* immediate_context)
{
	immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &constant_data, 0, 0);
	immediate_context->PSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());

	ID3D11ShaderResourceView* shader_resource_views[] =
	{
		low_freq_perlin_worley_shader_resource_view.Get(),
		high_freq_worley_shader_resource_view.Get(),
		weather_shader_resource_view.Get(),
#if 0
		gradient_stratus_shader_resource_view.Get(),
		gradient_cumulus_shader_resource_view.Get(),
		gradient_cumulonimbus_shader_resource_view.Get(),
		curl_noise_shader_resource_view.Get(),
#endif
	};
	fullscreen_quad->render(immediate_context, shader_resource_views, 0, _countof(shader_resource_views), cloudscapes_ps.Get());
}