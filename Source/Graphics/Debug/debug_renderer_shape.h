#pragma once

#include <vector>
#include <wrl.h>
#include <d3d11.h>
#include <DirectXMath.h>

// デバッグ用プリミティブ描画
class debug_renderer_shape
{
public:
	debug_renderer_shape(ID3D11Device* device);
	~debug_renderer_shape() = default;

	// 箱描画
	void draw_box(
		const DirectX::XMFLOAT3& position,
		const DirectX::XMFLOAT3& angle,
		const DirectX::XMFLOAT3& size,
		const DirectX::XMFLOAT4& color);

	// 球描画
	void draw_sphere(
		const DirectX::XMFLOAT3& position,
		float radius,
		const DirectX::XMFLOAT4& color);

	// カプセル描画
	void draw_capsule(
		const DirectX::XMFLOAT4X4& transform,
		float radius,
		float height,
		const DirectX::XMFLOAT4& color);

	void draw_cylinder(
		const DirectX::XMFLOAT3& position,
		const DirectX::XMFLOAT3& angle,
		float radius,
		float height,
		const DirectX::XMFLOAT4& color
	);

	// 骨描画
	void draw_bone(
		const DirectX::XMFLOAT4X4& transform,
		float length,
		const DirectX::XMFLOAT4& color);

	// 描画実行
	void render(
		ID3D11DeviceContext* dc,
		const DirectX::XMFLOAT4X4& view,
		const DirectX::XMFLOAT4X4& projection);

private:
	struct mesh // メッシュ
	{
		Microsoft::WRL::ComPtr<ID3D11Buffer> vertex_buffer; // 頂点バッファ
		UINT								 vertex_count;  // 頂点数
	};

	struct instance // インスタンス
	{
		mesh*				mesh;			 // メッシュ
		DirectX::XMFLOAT4X4 world_transform; // ワールド座標
		DirectX::XMFLOAT4   color;           // 色
	};

	// メッシュ用定数バッファ
	struct mesh_constants
	{
		DirectX::XMFLOAT4X4 world_view_projection; // ビュープロジェクション
		DirectX::XMFLOAT4   color;				   // 色
	};

	// メッシュ生成
	void create_mesh(ID3D11Device* device, const std::vector<DirectX::XMFLOAT3>& vertices, mesh& mesh);

	// 箱メッシュ作成
	void create_box_mesh(ID3D11Device* device, float width, float height, float depth);

	// 球メッシュ作成
	void create_sphere_mesh(ID3D11Device* device, float radius, int subdivisions);

	// 半球メッシュ作成
	void create_half_sphere_mesh(ID3D11Device* device, float radius, int subdivisions);

	// 円柱
	void create_cylinder_mesh(ID3D11Device* device, float radius1, float radius2, float start, float height, int subdivisions);

	// 骨メッシュ作成
	void create_bone_mesh(ID3D11Device* device, float length);

private:
	mesh box_mesh;		   // 箱メッシュ
	mesh sphere_mesh;      // 球メッシュ
	mesh half_sphere_mesh; // 半球メッシュ
	mesh cylinder_mesh;    // 円柱メッシュ
	mesh bone_mesh;        // 骨メッシュ

	std::vector<instance> instances; // インスタンス群

	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader;   // 頂点シェーダー
	Microsoft::WRL::ComPtr<ID3D11PixelShader>  pixel_shader;    // ピクセルシェーダー
	Microsoft::WRL::ComPtr<ID3D11InputLayout>  input_layout;    // インプットレイアウト
	Microsoft::WRL::ComPtr<ID3D11Buffer>	   constant_buffer; // 定数バッファ
};
