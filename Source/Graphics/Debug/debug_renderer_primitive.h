#pragma once

#include <vector>
#include <wrl.h>
#include <d3d11.h>
#include <DirectXMath.h>

class debug_renderer_primitive
{
public:
	debug_renderer_primitive(ID3D11Device* device);
	~debug_renderer_primitive() = default;

	// 頂点追加
	void add_vertex(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT4& color);

	// 軸描画(D3D11_PRIMITIVE_TOPOLOGY_LINELIST)
	void draw_axis(const DirectX::XMFLOAT4X4& transform, const DirectX::XMFLOAT4& color);

	// グリッド描画(D3D11_PRIMITIVE_TOPOLOGY_LINELIST)
	void draw_grid(int subdivisions, float scale);

	// 描画
	void render(
		ID3D11DeviceContext* dc,
		const DirectX::XMFLOAT4X4& view,
		const DirectX::XMFLOAT4X4& projection,
		D3D11_PRIMITIVE_TOPOLOGY primitive_topology);

private:
	static const UINT vertex_capacity = 3 * 1024;

	struct scene_constants // シーン用定数バッファ
	{
		DirectX::XMFLOAT4X4 view_projection; // ビュープロジェクション
		DirectX::XMFLOAT4	color;           // 色
	};

	struct vertex // 頂点情報
	{
		DirectX::XMFLOAT3 position; // 位置
		DirectX::XMFLOAT4 color;    // 色
	};
	std::vector<vertex>	vertices; // 頂点群

	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader;   // 頂点シェーダー
	Microsoft::WRL::ComPtr<ID3D11PixelShader>  pixel_shader;    // ピクセルシェーダー
	Microsoft::WRL::ComPtr<ID3D11InputLayout>  input_layout;    // インプットレイアウト
	Microsoft::WRL::ComPtr<ID3D11Buffer>	   vertex_buffer;   // 頂点バッファ
	Microsoft::WRL::ComPtr<ID3D11Buffer>	   constant_buffer; // 定数バッファ
};