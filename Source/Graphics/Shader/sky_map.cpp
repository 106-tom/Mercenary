#include "sky_map.h"
#include "Graphics/Common/graphics.h"
#include "Graphics/Common/gpu_resource.h"

#include "System/Common/misc.h"

sky_map::sky_map(ID3D11Device* device, const char* filename, bool generate_mips)
{
	// レンダーステート作成
	render_states = std::make_unique<render_state>(graphics::instance().get_device());

	// 空テクスチャ読み込み
	gpu_resource::load_texture(device, filename, shader_resource_view.GetAddressOf(), NULL);

	// 頂点シェーダー作成
	gpu_resource::create_vs_from_cso(device, "Asset/Shader/sky_map_vs.cso", sky_map_vs.GetAddressOf(), NULL, NULL, 0);
	// ピクセルシェーダー作成
	gpu_resource::create_ps_from_cso(device, "Asset/Shader/sky_map_ps.cso", sky_map_ps.GetAddressOf());

	// 定数バッファ作成
	gpu_resource::create_constant_buffer(device, sizeof(sky_map_constants), constant_buffer.GetAddressOf());
}

// 描画処理
void sky_map::render(ID3D11DeviceContext* immediate_context, const DirectX::XMFLOAT4X4& view_projection)
{
	// 深度ステンシルステート設定
	immediate_context->OMSetDepthStencilState(render_states->get_depth_stencil_state(depth_state::no_test_no_write), 0);
	// ラスタライザステート設定
	immediate_context->RSSetState(render_states->get_rasterizer_state(rasterizer_state::solid_cull_none));
	// 頂点バッファ設定
	immediate_context->IASetVertexBuffers(0, 0, NULL, NULL, NULL);
	// プリミティブトポロジー設定
	immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	// インプットレイアウト設定
	immediate_context->IASetInputLayout(NULL);

	// 頂点シェーダー設定
	immediate_context->VSSetShader(sky_map_vs.Get(), 0, 0);
	// ピクセルシェーダー設定
	immediate_context->PSSetShader(sky_map_ps.Get(), 0, 0);

	// シェーダーリソース設定
	immediate_context->PSSetShaderResources(0, 1, shader_resource_view.GetAddressOf());

	// 定数バッファ更新
	sky_map_constants data;
	DirectX::XMStoreFloat4x4(&data.inverse_view_projection, DirectX::XMMatrixInverse(NULL, DirectX::XMLoadFloat4x4(&view_projection)));
	immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0);
	immediate_context->PSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());

	// 描画
	immediate_context->Draw(4, 0);

	// 深度ステンシル,ラスタライザを元に戻す
	immediate_context->OMSetDepthStencilState(render_states->get_depth_stencil_state(depth_state::test_and_write), 0);
	immediate_context->RSSetState(render_states->get_rasterizer_state(rasterizer_state::solid));
	
	// シェーダー初期化
	immediate_context->VSSetShader(NULL, 0, 0);
	immediate_context->PSSetShader(NULL, 0, 0);
}