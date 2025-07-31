#pragma once

#include <d3d11.h>

// GPUリソース
class gpu_resource
{
public:
	// 定数バッファー作成
    static HRESULT create_constant_buffer(
		ID3D11Device* device,
		UINT buffer_size,
		ID3D11Buffer** constant_buffer,
		bool use_map = false);

	// 頂点シェーダー作成
	static HRESULT create_vs_from_cso(
		ID3D11Device* device, 
		const char* cso_name,
		ID3D11VertexShader** vertex_shader, 
		ID3D11InputLayout** input_layout, 
		D3D11_INPUT_ELEMENT_DESC* input_element_desc, 
		UINT num_elements);

	// ピクセルシェーダー作成
	static HRESULT create_ps_from_cso(
		ID3D11Device* device, 
		const char* cso_name, 
		ID3D11PixelShader** pixel_shader);

	// ジオメトリシェーダー作成
	static HRESULT create_gs_from_cso(
		ID3D11Device* device, 
		const char* cso_name, 
		ID3D11GeometryShader** geometry_shader);

	// コンピュートシェーダー作成
	static HRESULT create_cs_from_cso(
		ID3D11Device* device,
		const char* cso_name, 
		ID3D11ComputeShader** compute_shader);


	// テクスチャ読み込み
	static HRESULT load_texture(
		ID3D11Device* device,
		const char* filename,
		ID3D11ShaderResourceView** shader_resource_view,
		D3D11_TEXTURE2D_DESC* texture2d_desc = nullptr);

	// テクスチャ読み込み
	static HRESULT load_texture(
		ID3D11Device* device,
		const void* data,
		size_t size,
		ID3D11ShaderResourceView** shader_resource_view,
		D3D11_TEXTURE2D_DESC* texture2d_desc = nullptr);

	// ダミーテクスチャ作成
	static HRESULT create_dummy_texture(
		ID3D11Device* device,
		UINT color,
		ID3D11ShaderResourceView** shader_resource_view,
		D3D11_TEXTURE2D_DESC* texture2d_desc = nullptr);
};