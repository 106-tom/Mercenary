#pragma once

#include <d3d11.h>
#include <directxmath.h>
#include <vector>
#include <string>
#include <DirectXCollision.h>

// コリジョン用メッシュ
class collision_mesh
{
public:
	collision_mesh(ID3D11Device* device, const std::string& filename);

	// レイキャスト
	bool raycast(
		_In_ DirectX::XMFLOAT3 ray_position, 
		_In_ DirectX::XMFLOAT3 ray_direction, 
		_In_ const DirectX::XMFLOAT4X4& transform, 
		_Out_ DirectX::XMFLOAT3& intersection_position, 
		_Out_ DirectX::XMFLOAT3& intersection_normal,
		_In_ float ray_length_limit = 1.0e+7f, 
		_In_ bool skip_if = false/*Once the first intersection is found, the process is interrupted.*/) const;


	// デバッグ用のメッシュ等表示処理
	void draw_debug();

	// ImGui描画処理
	void draw_imgui();

private:
	struct mesh // メッシュ
	{
		std::string name; // 名前

		struct subset // サブセット
		{
			std::string					   material_name; // マテリアルの名前
			std::vector<DirectX::XMFLOAT3> positions;	  // 位置
		};
		std::vector<subset> subsets; // サブセット群

		DirectX::XMFLOAT3 bounding_box[2] // バウンディングボックス
		{
			{ +D3D11_FLOAT32_MAX, +D3D11_FLOAT32_MAX, +D3D11_FLOAT32_MAX },
			{ -D3D11_FLOAT32_MAX, -D3D11_FLOAT32_MAX, -D3D11_FLOAT32_MAX }
		};
	};
	std::vector<mesh> meshes; // メッシュ群

	struct triangle // ポリゴンの三角形
	{
		DirectX::XMFLOAT3 positions[3]; // 位置
	};
	std::vector<triangle> triangles; // 三角形群
	
	struct area // 空間分割エリア
	{
		DirectX::BoundingBox bounding_box;     // バウンディングボックス
		std::vector<int>	 triangle_indices; // 三角形の番号
	};
	std::vector<area> areas; // エリア群

	size_t triangle_count; // 三角形の数
	int triangle_index = 0;
///---------------------- デバッグ用 ----------------------///
	bool is_space_division = true;
};