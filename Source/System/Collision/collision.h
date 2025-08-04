#pragma once

#include <DirectXMath.h>
#include <DirectXCollision.h>
#include <d3d11.h>

// ヒット結果
struct hit_result
{
	DirectX::XMFLOAT3 position = { 0.0f,0.0f,0.0f }; // 位置
	DirectX::XMFLOAT3 normal = { 0.0f,0.0f,0.0f };   // 法線
	float             distance = 0.0f;               // 距離
	int               material_index = -1;           // マテリアル
};

// コリジョン
class collision
{
public:
	// 円柱と円柱の交差判定
	bool intersect_cylinder_vs_cylinder(
		const DirectX::XMFLOAT3& position_a,
		float radius_a,
		float height_a,
		const DirectX::XMFLOAT3& position_b,
		float radius_b,
		float height_b,
		DirectX::XMFLOAT3& out_position_b
	);

	// 球と円柱の交差判定
	bool intersect_sphere_vs_cylinder(
		const DirectX::XMFLOAT3& sphere_position,
		float sphere_radius,
		const DirectX::XMFLOAT3& cylinder_position,
		float cylinder_radius,
		float cylinder_height,
		DirectX::XMFLOAT3& out_cylinder_position
	);

	// レイと球の交差判定
	bool intersect_ray_vs_sphere(
		DirectX::XMVECTOR rayOrigin,    // レイの始点
		DirectX::XMVECTOR rayDirection, // レイの方向（正規化済み）
		DirectX::XMVECTOR sphereCenter, // 球の中心
		float sphere_radius,            // 球の半径
		float& t_min					// 衝突するtの値（最小)
	);                  

	// レイと円柱の交差判定
	bool intersect_ray_vs_cylinder(
		const DirectX::XMVECTOR& rayOrigin,          // レイの始点
		const DirectX::XMVECTOR& rayDirection,       // レイの方向ベクトル（正規化されている）
		const DirectX::XMVECTOR& cylinderBaseCenter, // 円柱の底面の中心位置
		const DirectX::XMVECTOR& cylinderAxis,       // 円柱の軸方向ベクトル（正規化されている）
		float cylinder_radius,                       // 円柱の半径
		float cylinder_height,                       // 円柱の高さ
		float& t_min
	);

	// レイとモデルの交差判定
	int intersect_ray_vs_triangles
	(
		const float* positions, // vertices
		const uint32_t offset, // bytes
		const uint32_t stride, // bytes
		const uint32_t* indices,
		const size_t index_count,
		const DirectX::XMFLOAT4& ray_position,
		const DirectX::XMFLOAT4& ray_direction,
		DirectX::XMFLOAT4& intersection_point,
		DirectX::XMFLOAT3& intersection_normal,
		float& distance,
		const bool RHS = true
	);

	// スクリーンからワールド座標へ変換
	DirectX::XMFLOAT4 convert_screen_to_world(
		LONG x/*screen*/, LONG y/*screen*/,
		float z/*ndc*/,
		D3D11_VIEWPORT vp,
		const DirectX::XMFLOAT4X4& view_projection);
};