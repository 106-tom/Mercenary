#pragma once

#include <directxmath.h>
#include <utility>

int intersect_ray_triangles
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