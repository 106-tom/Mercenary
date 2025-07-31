#pragma once

#include <d3d11.h>
#include <wrl.h>
#include <memory>
#include <directxmath.h>

#include "Graphics/Common/render_state.h"

class sky_map
{
public:
	sky_map(ID3D11Device* device, const char* filename, bool generate_mips = false);
	~sky_map() = default;

	// 描画処理
	void render(ID3D11DeviceContext* immediate_context, const DirectX::XMFLOAT4X4& view_projection);

private:

	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view;   // シェーダーリソースビュー

	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_stencil_states[2]; // 深度ステンシルステート
	D3D11_DEPTH_STENCIL_DESC                        depth_stencil_desc{};    // 深度ステンシルデスク

	Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizer_states[2]; // ラスタライザステート
	D3D11_RASTERIZER_DESC                         rasterizer_desc{};    // ラスタライザデスク

	Microsoft::WRL::ComPtr<ID3D11VertexShader> sky_map_vs; // 頂点シェーダー
	Microsoft::WRL::ComPtr<ID3D11PixelShader>  sky_map_ps; // ピクセルシェーダー

	// スカイマップ用定数バッファ
	struct sky_map_constants
	{
		DirectX::XMFLOAT4X4 inverse_view_projection; // 逆行列
	};
	Microsoft::WRL::ComPtr<ID3D11Buffer> constant_buffer; // 定数バッファ

	std::unique_ptr<render_state> render_states; // レンダーステート
};
