#include<vector>

#include "bloom.h"
#include "Graphics/Common/gpu_resource.h"
#include "System/Common/misc.h"

bloom::bloom(ID3D11Device* device, uint32_t width, uint32_t height)
{
	offscreen = std::make_unique<fullscreen_quad>(device);

	glow_extraction = std::make_unique<framebuffer>(device, width, height, false);
	for (size_t downsampled_index = 0; downsampled_index < downsampled_count; ++downsampled_index)
	{
		blur[downsampled_index][0] = std::make_unique<framebuffer>(device, width >> downsampled_index, height >> downsampled_index, false);
		blur[downsampled_index][1] = std::make_unique<framebuffer>(device, width >> downsampled_index, height >> downsampled_index, false);
	}
	gpu_resource::create_ps_from_cso(device, "Asset/Shader/bloom_ps.cso", glow_extraction_ps.GetAddressOf());
	gpu_resource::create_ps_from_cso(device, "Asset/Shader/blur_downsampling_ps.cso", blur_downsampling_ps.GetAddressOf());
	gpu_resource::create_ps_from_cso(device, "Asset/Shader/blur_horizontal_ps.cso",   blur_horizontal_ps.GetAddressOf());
	gpu_resource::create_ps_from_cso(device, "Asset/Shader/blur_vertical_ps.cso",     blur_vertical_ps.GetAddressOf());
	gpu_resource::create_ps_from_cso(device, "Asset/Shader/blur_upsampling_ps.cso",   blur_upsampling_ps.GetAddressOf());

	HRESULT hr{ S_OK };

	D3D11_RASTERIZER_DESC rasterizer_desc{};
	rasterizer_desc.FillMode = D3D11_FILL_SOLID;
	rasterizer_desc.CullMode = D3D11_CULL_BACK;
	rasterizer_desc.FrontCounterClockwise = FALSE;
	rasterizer_desc.DepthBias = 0;
	rasterizer_desc.DepthBiasClamp = 0;
	rasterizer_desc.SlopeScaledDepthBias = 0;
	rasterizer_desc.DepthClipEnable = TRUE;
	rasterizer_desc.ScissorEnable = FALSE;
	rasterizer_desc.MultisampleEnable = FALSE;
	rasterizer_desc.AntialiasedLineEnable = FALSE;
	hr = device->CreateRasterizerState(&rasterizer_desc, rasterizer_state.GetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	D3D11_DEPTH_STENCIL_DESC depth_stencil_desc{};
	depth_stencil_desc.DepthEnable = FALSE;
	depth_stencil_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
	depth_stencil_desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
	hr = device->CreateDepthStencilState(&depth_stencil_desc, depth_stencil_state.GetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	D3D11_BLEND_DESC blend_desc{};
	blend_desc.AlphaToCoverageEnable = FALSE;
	blend_desc.IndependentBlendEnable = FALSE;
	blend_desc.RenderTarget[0].BlendEnable = FALSE;
	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blend_desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	hr = device->CreateBlendState(&blend_desc, blend_state.GetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	D3D11_BUFFER_DESC buffer_desc{};
	buffer_desc.ByteWidth = sizeof(bloom_constants);
	buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	buffer_desc.CPUAccessFlags = 0;
	buffer_desc.MiscFlags = 0;
	buffer_desc.StructureByteStride = 0;
	hr = device->CreateBuffer(&buffer_desc, nullptr, constant_buffer.GetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
}

void bloom::make(ID3D11DeviceContext* immediate_context, ID3D11ShaderResourceView* color_map)
{
	// Store current states
	ID3D11ShaderResourceView* null_shader_resource_view{};
	ID3D11ShaderResourceView* cached_shader_resource_views[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT]{};
	immediate_context->PSGetShaderResources(0, downsampled_count, cached_shader_resource_views);

	Microsoft::WRL::ComPtr<ID3D11DepthStencilState>  cached_depth_stencil_state;
	Microsoft::WRL::ComPtr<ID3D11RasterizerState>  cached_rasterizer_state;
	Microsoft::WRL::ComPtr<ID3D11BlendState>  cached_blend_state;
	FLOAT blend_factor[4];
	UINT sample_mask;
	immediate_context->OMGetDepthStencilState(cached_depth_stencil_state.GetAddressOf(), 0);
	immediate_context->RSGetState(cached_rasterizer_state.GetAddressOf());
	immediate_context->OMGetBlendState(cached_blend_state.GetAddressOf(), blend_factor, &sample_mask);

	Microsoft::WRL::ComPtr<ID3D11Buffer>  cached_constant_buffer;
	immediate_context->PSGetConstantBuffers(12, 1, cached_constant_buffer.GetAddressOf());

	// Bind states
	immediate_context->OMSetDepthStencilState(depth_stencil_state.Get(), 0);
	immediate_context->RSSetState(rasterizer_state.Get());
	immediate_context->OMSetBlendState(blend_state.Get(), nullptr, 0xFFFFFFFF);

	bloom_constants data{};
	data.bloom_extraction_threshold = bloom_extraction_threshold;
	data.bloom_intensity = bloom_intensity;
	immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0);
	immediate_context->PSSetConstantBuffers(12, 1, constant_buffer.GetAddressOf());

	// Extracting bright color
	glow_extraction->clear(immediate_context, 0, 0, 0, 1);
	glow_extraction->begin(immediate_context);
	offscreen->render(immediate_context, &color_map, 0, 1, glow_extraction_ps.Get());
	glow_extraction->end(immediate_context);
	immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);

	// Gaussian blur
	// Efficient Gaussian blur with linear sampling
	// http://rastergrid.com/blog/2010/09/efficient-gaussian-blur-with-linear-sampling/
	// Downsampling
	blur[0][0]->clear(immediate_context, 0, 0, 0, 1);
	blur[0][0]->begin(immediate_context);
	offscreen->render(immediate_context, glow_extraction->shader_resource_views[0].GetAddressOf(), 0, 1, blur_downsampling_ps.Get());
	blur[0][0]->end(immediate_context);
	immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);

	// Ping-pong gaussian blur
	blur[0][1]->clear(immediate_context, 0, 0, 0, 1);
	blur[0][1]->begin(immediate_context);
	offscreen->render(immediate_context, blur[0][0]->shader_resource_views[0].GetAddressOf(), 0, 1, blur_horizontal_ps.Get());
	blur[0][1]->end(immediate_context);
	immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);

	blur[0][0]->clear(immediate_context, 0, 0, 0, 1);
	blur[0][0]->begin(immediate_context);
	offscreen->render(immediate_context, blur[0][1]->shader_resource_views[0].GetAddressOf(), 0, 1, blur_vertical_ps.Get());
	blur[0][0]->end(immediate_context);
	immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);

	for (size_t downsampled_index = 1; downsampled_index < downsampled_count; ++downsampled_index)
	{
		// Downsampling
		blur[downsampled_index][0]->clear(immediate_context, 0, 0, 0, 1);
		blur[downsampled_index][0]->begin(immediate_context);
		offscreen->render(immediate_context, blur[downsampled_index - 1][0]->shader_resource_views[0].GetAddressOf(), 0, 1, blur_downsampling_ps.Get());
		blur[downsampled_index][0]->end(immediate_context);
		immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);

		// Ping-pong gaussian blur
		blur[downsampled_index][1]->clear(immediate_context, 0, 0, 0, 1);
		blur[downsampled_index][1]->begin(immediate_context);
		offscreen->render(immediate_context, blur[downsampled_index][0]->shader_resource_views[0].GetAddressOf(), 0, 1, blur_horizontal_ps.Get());
		blur[downsampled_index][1]->end(immediate_context);
		immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);

		blur[downsampled_index][0]->clear(immediate_context, 0, 0, 0, 1);
		blur[downsampled_index][0]->begin(immediate_context);
		offscreen->render(immediate_context, blur[downsampled_index][1]->shader_resource_views[0].GetAddressOf(), 0, 1, blur_vertical_ps.Get());
		blur[downsampled_index][0]->end(immediate_context);
		immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);
	}

	// Downsampling
	glow_extraction->clear(immediate_context, 0, 0, 0, 1);
	glow_extraction->begin(immediate_context);
	std::vector<ID3D11ShaderResourceView*> shader_resource_views;
	for (size_t downsampled_index = 0; downsampled_index < downsampled_count; ++downsampled_index)
	{
		shader_resource_views.push_back(blur[downsampled_index][0]->shader_resource_views[0].Get());
	}
	offscreen->render(immediate_context, shader_resource_views.data(), 0, downsampled_count, blur_upsampling_ps.Get());
	glow_extraction->end(immediate_context);
	immediate_context->PSSetShaderResources(0, 1, &null_shader_resource_view);

	// Restore states
	immediate_context->PSSetConstantBuffers(8, 1, cached_constant_buffer.GetAddressOf());

	immediate_context->OMSetDepthStencilState(cached_depth_stencil_state.Get(), 0);
	immediate_context->RSSetState(cached_rasterizer_state.Get());
	immediate_context->OMSetBlendState(cached_blend_state.Get(), blend_factor, sample_mask);

	immediate_context->PSSetShaderResources(0, downsampled_count, cached_shader_resource_views);
	for (ID3D11ShaderResourceView* cached_shader_resource_view : cached_shader_resource_views)
	{
		if (cached_shader_resource_view) cached_shader_resource_view->Release();
	}
}

