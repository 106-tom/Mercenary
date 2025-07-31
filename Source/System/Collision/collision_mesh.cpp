#include "collision_mesh.h"

#include <stack>
#include <functional>

#define TINYGLTF_NO_EXTERNAL_IMAGE
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "tinygltf-release/tiny_gltf.h"

#include "imgui/imgui.h"

#include "Graphics/Common/graphics.h"

#include "System/Camera/camera.h"
#include <unordered_set>

static bool null_load_image_data(tinygltf::Image*, const int, std::string*, std::string*, int, int, const unsigned char*, int, void*)
{
	return true;
}

collision_mesh::collision_mesh(ID3D11Device* device, const std::string& filename)
{
	// メッシュを作成する
	tinygltf::TinyGLTF tiny_gltf;
	tiny_gltf.SetImageLoader(null_load_image_data, nullptr);

	tinygltf::Model gltf_model;
	std::string error, warning;
	bool succeeded{ false };

	if (filename.find(".glb") != std::string::npos)
	{
		succeeded = tiny_gltf.LoadBinaryFromFile(&gltf_model, &error, &warning, filename.c_str());
	}
	else if (filename.find(".gltf") != std::string::npos)
	{
		succeeded = tiny_gltf.LoadASCIIFromFile(&gltf_model, &error, &warning, filename.c_str());
	}
	assert(succeeded && "Failed to load glTF file");

	std::stack<DirectX::XMFLOAT4X4> parent_global_transforms;

	// エリア分割AABB用サイズ
	DirectX::XMVECTOR volumeMin = DirectX::XMVectorReplicate(FLT_MAX);
	DirectX::XMVECTOR volumeMax = DirectX::XMVectorReplicate(-FLT_MAX);

	std::function<void(int)> traverse = [&](int node_index)
		{
			decltype(gltf_model.nodes)::value_type gltf_node = gltf_model.nodes.at(node_index);

			DirectX::XMFLOAT4X4 global_transform = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
			if (!gltf_node.matrix.empty())
			{
				DirectX::XMFLOAT4X4 transform = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
				for (size_t row = 0; row < 4; row++)
				{
					for (size_t column = 0; column < 4; column++)
					{
						transform(row, column) = static_cast<float>(gltf_node.matrix.at(4 * row + column));
					}
				}
				DirectX::XMStoreFloat4x4(&global_transform, DirectX::XMLoadFloat4x4(&transform) * DirectX::XMLoadFloat4x4(&parent_global_transforms.top()));
			}
			else
			{
				DirectX::XMMATRIX S = gltf_node.scale.size() > 0 ? DirectX::XMMatrixScaling(static_cast<float>(gltf_node.scale.at(0)), static_cast<float>(gltf_node.scale.at(1)), static_cast<float>(gltf_node.scale.at(2))) : DirectX::XMMatrixIdentity();
				DirectX::XMMATRIX R = gltf_node.rotation.size() > 0 ? DirectX::XMMatrixRotationQuaternion(DirectX::XMVectorSet(static_cast<float>(gltf_node.rotation.at(0)), static_cast<float>(gltf_node.rotation.at(1)), static_cast<float>(gltf_node.rotation.at(2)), static_cast<float>(gltf_node.rotation.at(3)))) : DirectX::XMMatrixIdentity();
				DirectX::XMMATRIX T = gltf_node.translation.size() > 0 ? DirectX::XMMatrixTranslation(static_cast<float>(gltf_node.translation.at(0)), static_cast<float>(gltf_node.translation.at(1)), static_cast<float>(gltf_node.translation.at(2))) : DirectX::XMMatrixIdentity();
				DirectX::XMStoreFloat4x4(&global_transform, S * R * T * DirectX::XMLoadFloat4x4(&parent_global_transforms.top()));
			}

			if (gltf_node.mesh > -1)
			{
				std::vector<tinygltf::Mesh>::const_reference gltf_mesh = gltf_model.meshes.at(gltf_node.mesh);
				decltype(meshes)::reference mesh = meshes.emplace_back();
				mesh.name = gltf_mesh.name;
				for (std::vector<tinygltf::Primitive>::const_reference gltf_primitive : gltf_mesh.primitives)
				{
					std::vector<tinygltf::Material>::const_reference gltf_material = gltf_model.materials.at(gltf_primitive.material);
					decltype(mesh.subsets)::reference subset = mesh.subsets.emplace_back();
					subset.material_name = gltf_material.name;

					const tinygltf::Accessor& index_accessor = gltf_model.accessors.at(gltf_primitive.indices);
					const tinygltf::BufferView& index_buffer_view = gltf_model.bufferViews.at(index_accessor.bufferView);
					assert(index_accessor.type == TINYGLTF_TYPE_SCALAR);
					assert(index_accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT);
					unsigned int* indices = reinterpret_cast<unsigned int*>(gltf_model.buffers.at(index_buffer_view.buffer).data.data() + index_buffer_view.byteOffset + index_accessor.byteOffset);

					const tinygltf::Accessor& position_accessor = gltf_model.accessors.at(gltf_primitive.attributes.at("POSITION"));
					const tinygltf::BufferView& position_buffer_view = gltf_model.bufferViews.at(position_accessor.bufferView);
					DirectX::XMFLOAT3* positions = reinterpret_cast<DirectX::XMFLOAT3*>(gltf_model.buffers.at(position_buffer_view.buffer).data.data() + position_buffer_view.byteOffset + position_accessor.byteOffset);

					// モデルAABBのサイズを図る
					for (size_t i = 0; i < index_accessor.count; i += 3)
					{
						triangle triangle;
						for (int v = 0; v < 3; ++v)
						{
							unsigned int index = indices[i + v];
							DirectX::XMFLOAT3 position = positions[index];
							DirectX::XMStoreFloat3(&triangle.positions[v], DirectX::XMVector3TransformCoord(XMLoadFloat3(&position), DirectX::XMLoadFloat4x4(&global_transform)));
							DirectX::XMVECTOR vertices = DirectX::XMLoadFloat3(&triangle.positions[v]);
							volumeMin = DirectX::XMVectorMin(volumeMin, vertices);
							volumeMax = DirectX::XMVectorMax(volumeMax, vertices);
						}
						triangles.push_back(triangle);
					}

					// レイキャスト用データ取得
					for (size_t index_index = 0; index_index < index_accessor.count; ++index_index)
					{
						unsigned int index = indices[index_index];
						DirectX::XMFLOAT3 position = positions[index];
						DirectX::XMStoreFloat3(&position, XMVector3TransformCoord(XMLoadFloat3(&position), DirectX::XMLoadFloat4x4(&global_transform)));
						subset.positions.emplace_back(position);
					}
				}
			}
			for (decltype(gltf_node.children)::value_type child_index : gltf_node.children)
			{
				parent_global_transforms.push(global_transform);
				traverse(child_index);
				parent_global_transforms.pop();
			}
		};
	decltype(gltf_model.scenes)::const_reference gltf_scene = gltf_model.scenes.at(0);
	for (decltype(gltf_scene.nodes)::value_type root_node : gltf_scene.nodes)
	{
		parent_global_transforms.push({ 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 });
		traverse(root_node);
		parent_global_transforms.pop();
	}

	// モデルのAABBから指定サイズで分割されたコリジョンエリアを作成
	DirectX::XMFLOAT3 volume_min, volume_max;
	DirectX::XMStoreFloat3(&volume_min, volumeMin);
	DirectX::XMStoreFloat3(&volume_max, volumeMax);
	const int cell_size = 4;

	for (float x = volume_min.x; x < volume_max.x; x += cell_size)
	{
		for (float z = volume_min.z; z < volume_max.z; z += cell_size)
		{
			area area;
			area.bounding_box.Center = {
					x + cell_size * 0.5f,
					(volume_min.y + volume_max.y) * 0.5f,
					z + cell_size * 0.5f
			};
			area.bounding_box.Extents = {
				cell_size * 0.5f,
				(volume_max.y - volume_min.y) * 0.5f,
				cell_size * 0.5f
			};

			// このエリアに属する三角形を関連付け
			for (int i = 0; i < triangles.size(); ++i)
			{
				const auto& triangle = triangles[i];
				DirectX::BoundingBox triangle_bounding_box;
				DirectX::BoundingBox::CreateFromPoints(
					triangle_bounding_box,
					3,
					triangle.positions,
					sizeof(DirectX::XMFLOAT3));

				if (area.bounding_box.Intersects(triangle_bounding_box))
				{
					area.triangle_indices.emplace_back(i);
				}
			}
			areas.emplace_back(area);
		}
	}
}


bool collision_mesh::raycast(
	DirectX::XMFLOAT3 ray_position, 
	DirectX::XMFLOAT3 ray_direction, 
	const DirectX::XMFLOAT4X4& transform, 
	DirectX::XMFLOAT3& intersection_position, 
	DirectX::XMFLOAT3& intersection_normal, 
	float ray_length_limit, 
	bool skip_if) const
{
	using namespace DirectX;

	XMMATRIX T = XMLoadFloat4x4(&transform);
	XMMATRIX _T = XMMatrixInverse(NULL, T);

	// Convert to model space.
	XMStoreFloat3(&ray_position, XMVector3TransformCoord(XMLoadFloat3(&ray_position), _T));
	XMStoreFloat3(&ray_direction, XMVector3TransformNormal(XMLoadFloat3(&ray_direction), _T));

	const XMVECTOR P = XMLoadFloat3(&ray_position);
	const XMVECTOR D = XMVector3Normalize(XMLoadFloat3(&ray_direction));

	int intersection_count = 0;
	float closest_distance = FLT_MAX;

	for (decltype(meshes)::const_reference mesh : meshes)
	{
		for (decltype(mesh.subsets)::const_reference subset : mesh.subsets)
		{
			const XMFLOAT3* positions = subset.positions.data();
			const size_t triangle_count = subset.positions.size() / 3;
			for (size_t triangle_index = 0; triangle_index < triangle_count; triangle_index++)
			{
				const XMVECTOR A = XMLoadFloat3(&positions[triangle_index * 3 + 0]);
				const XMVECTOR B = XMLoadFloat3(&positions[triangle_index * 3 + 1]);
				const XMVECTOR C = XMLoadFloat3(&positions[triangle_index * 3 + 2]);

				const XMVECTOR N = XMVector3Normalize(XMVector3Cross(XMVectorSubtract(B, A), XMVectorSubtract(C, A)));
				const float d = XMVectorGetByIndex(XMVector3Dot(N, A), 0);
				const float denominator{ XMVectorGetByIndex(XMVector3Dot(N, D), 0) };
				if (denominator < 0) // Note that if N.D = 0 , then D is parallel to the plane and the ray does not intersect the plane.
				{
					const float numerator = d - XMVectorGetByIndex(XMVector3Dot(N, P), 0);
					const float t = numerator / denominator;

					if (t > 0 && t < ray_length_limit) // Forward and Length limit of Ray
					{
						XMVECTOR Q = XMVectorAdd(P, XMVectorScale(D, t));

						const XMVECTOR QA = XMVectorSubtract(A, Q);
						const XMVECTOR QB = XMVectorSubtract(B, Q);
						const XMVECTOR QC = XMVectorSubtract(C, Q);

						XMVECTOR U = XMVector3Cross(QB, QC);
						XMVECTOR V = XMVector3Cross(QC, QA);
						if (XMVectorGetByIndex(XMVector3Dot(U, V), 0) < 0)
						{
							continue;
						}

						XMVECTOR W = XMVector3Cross(QA, QB);
						if (XMVectorGetByIndex(XMVector3Dot(U, W), 0) < 0)
						{
							continue;
						}
						if (XMVectorGetByIndex(XMVector3Dot(V, W), 0) < 0)
						{
							continue;
						}
						intersection_count++;

						if (t < closest_distance)
						{
							closest_distance = t;

							XMStoreFloat3(&intersection_position, XMVector3TransformCoord(Q, T));
							XMStoreFloat3(&intersection_normal, XMVector3Normalize(XMVector3TransformNormal(N, T)));

							if (skip_if)
							{
								return true;
							}
						}
					}
				}
			}
		}
	}
	return intersection_count > 0;
}

// デバッグ描画
void collision_mesh::draw_debug()
{
	camera& camera = camera::instance();
	ID3D11DeviceContext* dc = graphics::instance().get_device_context();
	render_state* render_state = graphics::instance().get_render_state();
	debug_renderer_primitive* primitive_renderer = graphics::instance().get_debug_renderer_primitive();
	debug_renderer_shape* shape_renderer = graphics::instance().get_debug_renderer_shape();

	// レンダーステート設定
	dc->OMSetDepthStencilState(render_state->get_depth_stencil_state(depth_state::test_and_write), 0);
	dc->RSSetState(render_state->get_rasterizer_state(rasterizer_state::solid_cull_none));
	dc->OMSetBlendState(render_state->get_blend_state(blend_state::alpha), nullptr, 0xFFFFFFFF);
	
	// 三角形エッジ描画
	const DirectX::XMFLOAT4 edge_color = { 0, 0, 1, 1.0f };
	for (const triangle& triangle : triangles)
	{
		primitive_renderer->add_vertex(triangle.positions[0], edge_color);
		primitive_renderer->add_vertex(triangle.positions[1], edge_color);
		primitive_renderer->add_vertex(triangle.positions[1], edge_color);
		primitive_renderer->add_vertex(triangle.positions[2], edge_color);
		primitive_renderer->add_vertex(triangle.positions[2], edge_color);
		primitive_renderer->add_vertex(triangle.positions[0], edge_color);
	}
	primitive_renderer->render(dc, camera.get_view(), camera.get_projection(), D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	// バウンディングボックス描画
#if 1
	const DirectX::XMFLOAT4 box_color = { 0, 1, 0, 0.8f };
	const DirectX::XMFLOAT3 box_angle = { 0, 0, 0 };
	for (area& area : areas)
	{
		shape_renderer->draw_box(area.bounding_box.Center, box_angle, area.bounding_box.Extents, box_color);
	}
	shape_renderer->render(dc, camera.get_view(), camera.get_projection());
#endif
}

void collision_mesh::draw_imgui()
{
	ImGui::SetNextTreeNodeOpen(true, ImGuiSetCond_Once);
	if (ImGui::TreeNode("collsion_mesh"))
	{
		// エリアを分割するかどうか
		ImGui::Checkbox("space_division", &is_space_division);

		ImGui::TreePop();
	}
}