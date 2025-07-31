#pragma once

#include <d3d11.h>
#include <wrl.h>
#include <cstdint>

#include "System/Common/misc.h"

class multiple_render_targets
{
public:
	multiple_render_targets(ID3D11Device* device, UINT width, UINT height, UINT buffer_count) : buffer_count(buffer_count)
	{
		_ASSERT_EXPR(buffer_count <= max_buffer_count, L"The maximum number of buffers has been exceeded.");

		HRESULT hr = S_OK;

		for (UINT buffer_index = 0; buffer_index < buffer_count; ++buffer_index)
		{
			Microsoft::WRL::ComPtr<ID3D11Texture2D> render_target_buffer;

			D3D11_TEXTURE2D_DESC texture2d_desc = {};
			texture2d_desc.Width = width;
			texture2d_desc.Height = height;
			texture2d_desc.MipLevels = 1;
			texture2d_desc.ArraySize = 1;
			texture2d_desc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT; // DXGI_FORMAT_R8G8B8A8_UNORM : DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_R32G32B32A32_FLOAT
			texture2d_desc.SampleDesc.Count = 1;
			texture2d_desc.SampleDesc.Quality = 0;
			texture2d_desc.Usage = D3D11_USAGE_DEFAULT;
			texture2d_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
			texture2d_desc.CPUAccessFlags = 0;
			texture2d_desc.MiscFlags = 0;
			hr = device->CreateTexture2D(&texture2d_desc, 0, render_target_buffer.GetAddressOf());
			_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

			D3D11_RENDER_TARGET_VIEW_DESC render_target_view_desc = {};
			render_target_view_desc.Format = texture2d_desc.Format;
			render_target_view_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
			hr = device->CreateRenderTargetView(render_target_buffer.Get(), &render_target_view_desc, &render_target_views[buffer_index]);
			_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

			D3D11_SHADER_RESOURCE_VIEW_DESC shader_resource_view_desc = {};
			shader_resource_view_desc.Format = texture2d_desc.Format;
			shader_resource_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			shader_resource_view_desc.Texture2D.MipLevels = 1;
			hr = device->CreateShaderResourceView(render_target_buffer.Get(), &shader_resource_view_desc, &render_target_shader_resource_views[buffer_index]);
			_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
		}

		Microsoft::WRL::ComPtr<ID3D11Texture2D> depth_stencil_buffer;
		D3D11_TEXTURE2D_DESC texture2d_desc = {};
		texture2d_desc.Width = width;
		texture2d_desc.Height = height;
		texture2d_desc.MipLevels = 1;
		texture2d_desc.ArraySize = 1;
		texture2d_desc.Format = DXGI_FORMAT_R24G8_TYPELESS; //  DXGI_FORMAT_R24G8_TYPELESS : DXGI_FORMAT_R32_TYPELESS
		texture2d_desc.SampleDesc.Count = 1;
		texture2d_desc.SampleDesc.Quality = 0;
		texture2d_desc.Usage = D3D11_USAGE_DEFAULT;
		texture2d_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
		texture2d_desc.CPUAccessFlags = 0;
		texture2d_desc.MiscFlags = 0;
		hr = device->CreateTexture2D(&texture2d_desc, 0, depth_stencil_buffer.GetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		D3D11_DEPTH_STENCIL_VIEW_DESC depth_stencil_view_desc = {};
		depth_stencil_view_desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; // DXGI_FORMAT_D24_UNORM_S8_UINT : DXGI_FORMAT_D32_FLOAT
		depth_stencil_view_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		depth_stencil_view_desc.Flags = 0;
		hr = device->CreateDepthStencilView(depth_stencil_buffer.Get(), &depth_stencil_view_desc, &depth_stencil_view);
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		D3D11_SHADER_RESOURCE_VIEW_DESC shader_resource_view_desc = {};
		shader_resource_view_desc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;; // DXGI_FORMAT_R24_UNORM_X8_TYPELESS : DXGI_FORMAT_R32_FLOAT
		shader_resource_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		shader_resource_view_desc.Texture2D.MipLevels = 1;
		/// ‚±‚±
		hr = device->CreateShaderResourceView(depth_stencil_buffer.Get(), &shader_resource_view_desc, &depth_stencil_shader_resource_view);
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		for (UINT buffer_index = 0; buffer_index < buffer_count; ++buffer_index)
		{
			viewports[buffer_index].Width = static_cast<float>(width);
			viewports[buffer_index].Height = static_cast<float>(height);
			viewports[buffer_index].MinDepth = 0.0f;
			viewports[buffer_index].MaxDepth = 1.0f;
			viewports[buffer_index].TopLeftX = 0.0f;
			viewports[buffer_index].TopLeftY = 0.0f;
		}

	}
	virtual ~multiple_render_targets()
	{
		for (UINT buffer_index = 0; buffer_index < buffer_count; ++buffer_index)
		{
			if (render_target_views[buffer_index])
			{
				render_target_views[buffer_index]->Release();
			}
			if (render_target_shader_resource_views[buffer_index])
			{
				render_target_shader_resource_views[buffer_index]->Release();
			}
		}
		if (depth_stencil_view)
		{
			depth_stencil_view->Release();
		}
		if (depth_stencil_shader_resource_view)
		{
			depth_stencil_shader_resource_view->Release();
		}
	}

	const UINT buffer_count;
	static const UINT max_buffer_count = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
	ID3D11RenderTargetView* render_target_views[max_buffer_count];
	ID3D11ShaderResourceView* render_target_shader_resource_views[max_buffer_count];
	ID3D11DepthStencilView* depth_stencil_view;
	ID3D11ShaderResourceView* depth_stencil_shader_resource_view;
	D3D11_VIEWPORT viewports[max_buffer_count];

	void clear(ID3D11DeviceContext* immediate_context, float r = 0, float g = 0, float b = 0, float a = 1, float depth = 1)
	{
		float color[4]{ r, g, b, a };
		for (UINT buffer_index = 0; buffer_index < buffer_count; ++buffer_index)
		{
			immediate_context->ClearRenderTargetView(render_target_views[buffer_index], color);
		}
		immediate_context->ClearDepthStencilView(depth_stencil_view, D3D11_CLEAR_DEPTH, depth, 0);
	}
	void activate(ID3D11DeviceContext* immediate_context)
	{
		viewport_count = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
		immediate_context->RSGetViewports(&viewport_count, cached_viewports);
		immediate_context->OMGetRenderTargets(buffer_count, cached_render_target_views, &cached_depth_stencil_view);

		immediate_context->RSSetViewports(buffer_count, viewports);
		immediate_context->OMSetRenderTargets(buffer_count, render_target_views, depth_stencil_view);
	}
	void deactivate(ID3D11DeviceContext* immediate_context)
	{
#if 0
		// Note that unlike some other resource methods in Direct3D, all currently bound render targets will be unbound by calling OMSetRenderTargets(0, nullptr, nullptr);.
		immediate_context->OMSetRenderTargets(0, NULL, NULL);
#endif
		immediate_context->RSSetViewports(viewport_count, cached_viewports);
		immediate_context->OMSetRenderTargets(buffer_count, cached_render_target_views, cached_depth_stencil_view);
		for (UINT buffer_index = 0; buffer_index < buffer_count; ++buffer_index)
		{
			if (cached_render_target_views[buffer_index])
			{
				cached_render_target_views[buffer_index]->Release();
			}
		}
		if (cached_depth_stencil_view)
		{
			cached_depth_stencil_view->Release();
		}
	}

private:
	UINT viewport_count = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	D3D11_VIEWPORT cached_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	ID3D11RenderTargetView* cached_render_target_views[max_buffer_count];
	ID3D11DepthStencilView* cached_depth_stencil_view;
};