#include <dxgi.h>

#include "graphics.h"
#include "System/Common/misc.h"

void graphics::initialize(HWND hwnd)
{
	this->hwnd = hwnd;

	// フルスクリーン化
	if (fullscreen)
	{
		fullscreen_window(true);
	}

	RECT client_rect;
	GetClientRect(hwnd, &client_rect);
	framebuffer_dimensions.cx = 1920.0f;// client_rect.right - client_rect.left;
	framebuffer_dimensions.cy = 1080.0f;// client_rect.bottom - client_rect.top;

	HRESULT hr{ S_OK };

	// ハイパフォーマンスアダプタ作成
	UINT create_factory_flags{};
	Microsoft::WRL::ComPtr<IDXGIFactory6> dxgi_factory6;
	hr = CreateDXGIFactory2(create_factory_flags, IID_PPV_ARGS(dxgi_factory6.GetAddressOf()));
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
	get_high_performance_adapter(dxgi_factory6.Get(), adapter.GetAddressOf());

	UINT create_device_flags{ 0 };

	create_device_flags |= D3D11_CREATE_DEVICE_BGRA_SUPPORT;

	// デバイス作成
	D3D_FEATURE_LEVEL feature_levels{ D3D_FEATURE_LEVEL_11_1 };
	hr = D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, 0, create_device_flags, &feature_levels, 1, D3D11_SDK_VERSION, &device, NULL, &immediate_context);
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	// スワップチェーン作成
	create_swap_chain(dxgi_factory6.Get());

	// レンダーステート作成
	render_states = std::make_unique<render_state>(device.Get());

	// デバッグシェイプレンダラ作成
	debug_renderer_shapes = std::make_unique<debug_renderer_shape>(device.Get());

	// デバッグプリミティブレンダラ作成
	debug_renderer_primitives = std::make_unique<debug_renderer_primitive>(device.Get());
}

// フルスクリーン化
void graphics::fullscreen_window(bool fullscreen)
{
	GetWindowRect(hwnd, &windowed_rect);
	SetWindowLongPtrA(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW & ~(WS_CAPTION | WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_SYSMENU | WS_THICKFRAME));

	RECT fullscreen_window_rect;

	HRESULT hr{ E_FAIL };
	if (swap_chain)
	{
		Microsoft::WRL::ComPtr<IDXGIOutput> dxgi_output;
		hr = swap_chain->GetContainingOutput(&dxgi_output);
		if (hr == S_OK)
		{
			DXGI_OUTPUT_DESC output_desc;
			hr = dxgi_output->GetDesc(&output_desc);
			if (hr == S_OK)
			{
				fullscreen_window_rect = output_desc.DesktopCoordinates;
			}
		}
	}
	if (hr != S_OK)
	{
		DEVMODE devmode = {};
		devmode.dmSize = sizeof(DEVMODE);
		EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &devmode);

		fullscreen_window_rect = {
			devmode.dmPosition.x,
			devmode.dmPosition.y,
			devmode.dmPosition.x + static_cast<LONG>(devmode.dmPelsWidth),
			devmode.dmPosition.y + static_cast<LONG>(devmode.dmPelsHeight)
		};
	}
	SetWindowPos(
		hwnd,
		NULL,
		fullscreen_window_rect.left,
		fullscreen_window_rect.top,
		fullscreen_window_rect.right,
		fullscreen_window_rect.bottom,
		SWP_FRAMECHANGED | SWP_NOACTIVATE);

	ShowWindow(hwnd, SW_MAXIMIZE);
}

// アダプター取得
void graphics::get_high_performance_adapter(
	IDXGIFactory6* dxgi_factory6, 
	IDXGIAdapter3** dxgi_adapter3)
{
	HRESULT hr{ S_OK };

	Microsoft::WRL::ComPtr<IDXGIAdapter3> enumerated_adapter;
	for (UINT adapter_index = 0; DXGI_ERROR_NOT_FOUND != dxgi_factory6->EnumAdapterByGpuPreference(adapter_index, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(enumerated_adapter.ReleaseAndGetAddressOf())); ++adapter_index)
	{
		DXGI_ADAPTER_DESC1 adapter_desc;
		hr = enumerated_adapter->GetDesc1(&adapter_desc);
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		if (adapter_desc.VendorId == 0x1002/*AMD*/ || adapter_desc.VendorId == 0x10DE/*NVIDIA*/)
		{
			break;
		}
	}
	*dxgi_adapter3 = enumerated_adapter.Detach();
}

// スワップチェーン作成
void graphics::create_swap_chain(IDXGIFactory6* dxgi_factory6)
{
	HRESULT hr{ S_OK };

	if (swap_chain)
	{
		ID3D11RenderTargetView* null_render_target_view{};
		immediate_context->OMSetRenderTargets(1, &null_render_target_view, NULL);
		render_target_view.Reset();
#if 0
		immediate_context->Flush();
		immediate_context->ClearState();
#endif
		DXGI_SWAP_CHAIN_DESC swap_chain_desc{};
		swap_chain->GetDesc(&swap_chain_desc);
		hr = swap_chain->ResizeBuffers(swap_chain_desc.BufferCount, framebuffer_dimensions.cx, framebuffer_dimensions.cy, swap_chain_desc.BufferDesc.Format, swap_chain_desc.Flags);
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		Microsoft::WRL::ComPtr<ID3D11Texture2D> render_target_buffer;
		hr = swap_chain->GetBuffer(0, IID_PPV_ARGS(render_target_buffer.GetAddressOf()));
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
		D3D11_TEXTURE2D_DESC texture2d_desc;
		render_target_buffer->GetDesc(&texture2d_desc);

		hr = device->CreateRenderTargetView(render_target_buffer.Get(), NULL, render_target_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
	}
	else
	{
		BOOL allow_tearing = FALSE;
		if (SUCCEEDED(hr))
		{
			hr = dxgi_factory6->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allow_tearing, sizeof(allow_tearing));
		}
		tearing_supported = SUCCEEDED(hr) && allow_tearing;

		DXGI_SWAP_CHAIN_DESC1 swap_chain_desc1{};
		swap_chain_desc1.Width = framebuffer_dimensions.cx;
		swap_chain_desc1.Height = framebuffer_dimensions.cy;
		swap_chain_desc1.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		swap_chain_desc1.Stereo = FALSE;
		swap_chain_desc1.SampleDesc.Count = 1;
		swap_chain_desc1.SampleDesc.Quality = 0;
		swap_chain_desc1.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swap_chain_desc1.BufferCount = 2;
		swap_chain_desc1.Scaling = DXGI_SCALING_STRETCH;
		swap_chain_desc1.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		swap_chain_desc1.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
		swap_chain_desc1.Flags = tearing_supported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
		hr = dxgi_factory6->CreateSwapChainForHwnd(device.Get(), hwnd, &swap_chain_desc1, NULL, NULL, swap_chain.ReleaseAndGetAddressOf());
#if 0
		swap_chain_desc1.Flags |= DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
#endif
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		hr = dxgi_factory6->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		Microsoft::WRL::ComPtr<ID3D11Texture2D> render_target_buffer;
		hr = swap_chain->GetBuffer(0, IID_PPV_ARGS(render_target_buffer.GetAddressOf()));
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
		hr = device->CreateRenderTargetView(render_target_buffer.Get(), NULL, render_target_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
	}

	Microsoft::WRL::ComPtr<ID3D11Texture2D> depth_stencil_buffer{};
	D3D11_TEXTURE2D_DESC texture2d_desc{};
	texture2d_desc.Width = framebuffer_dimensions.cx;
	texture2d_desc.Height = framebuffer_dimensions.cy;
	texture2d_desc.MipLevels = 1;
	texture2d_desc.ArraySize = 1;
	texture2d_desc.Format = DXGI_FORMAT_R24G8_TYPELESS;
	texture2d_desc.SampleDesc.Count = 1;
	texture2d_desc.SampleDesc.Quality = 0;
	texture2d_desc.Usage = D3D11_USAGE_DEFAULT;
	texture2d_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	texture2d_desc.CPUAccessFlags = 0;
	texture2d_desc.MiscFlags = 0;
	hr = device->CreateTexture2D(&texture2d_desc, NULL, depth_stencil_buffer.GetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	D3D11_DEPTH_STENCIL_VIEW_DESC depth_stencil_view_desc{};
	depth_stencil_view_desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	depth_stencil_view_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	depth_stencil_view_desc.Texture2D.MipSlice = 0;
	hr = device->CreateDepthStencilView(depth_stencil_buffer.Get(), &depth_stencil_view_desc, depth_stencil_view.ReleaseAndGetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	D3D11_VIEWPORT viewport{};
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.Width = static_cast<float>(framebuffer_dimensions.cx);
	viewport.Height = static_cast<float>(framebuffer_dimensions.cy);
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	immediate_context->RSSetViewports(1, &viewport);
}

// クリア
void graphics::clear(float r, float g, float b, float a)
{
	// 初期化色
	float color[4]{ r, g, b, a };
	// レンダーターゲットビュー初期化
	immediate_context->ClearRenderTargetView(render_target_view.Get(), color);

	// 深度ステンシルビュー初期化
	immediate_context->ClearDepthStencilView(depth_stencil_view.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

// レンダーターゲット設定
void graphics::set_render_targets()
{
	immediate_context->RSSetViewports(1, &viewport);
	immediate_context->OMSetRenderTargets(1, render_target_view.GetAddressOf(), depth_stencil_view.Get());
}

// 画面表示
void graphics::present()
{
	UINT sync_interval{ vsync ? 1U : 0U };
	UINT flags = (tearing_supported && !vsync) ? DXGI_PRESENT_ALLOW_TEARING : 0;
	swap_chain->Present(sync_interval, flags);
}