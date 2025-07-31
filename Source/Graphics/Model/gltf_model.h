#pragma once

#define NOMINMAX

#include <d3d11.h>
#include <wrl.h>
#include <directxmath.h>
#include <unordered_map>
#include <filesystem>

#include "model_resource.h"

#include "System/Collision/collision.h"

// GLTFモデル
class model
{
public:
    model(std::shared_ptr<model_resource> resource);
    virtual ~model() = default;

    // アニメーションブレンド
    void blend_animations(
        std::vector<model_resource::node>& animated_nodes,
        model_resource::animation_data* animation_data,
        float elapsed_time,
        model_resource* resource);

    // インスタンス用バッファのマップ処理
    void mapping_instancing_buffer(ID3D11DeviceContext* immediate_context);

    // インスタンシング用プリミティブバッファの保存
    void save_instancing_primitive_data(
        ID3D11DeviceContext* immediate_context,
        const DirectX::XMFLOAT4X4& world,
        model_resource::animation_data animation_data
    );

    // インスタンシング描画
    void instancing_render(ID3D11DeviceContext* immediate_context);

    // 描画処理
    void render(
        ID3D11DeviceContext* immediate_context, 
        const DirectX::XMFLOAT4X4& world, 
        const std::vector<model_resource::node>& animated_nodes,
        bool is_shadow);

    // インスタンシング描画処理(アニメーション無し)
    void render(
        ID3D11DeviceContext* immediate_context, 
        ID3D11Buffer* world_matrices_buffer,
        const std::vector<model_resource::node>& animated_nodes,
        UINT instancing_count, 
        UINT start_instance_location = 0);

    // ジョイントポジション
    DirectX::XMFLOAT3 joint_position(
        size_t node_index,
        const std::vector<model_resource::node>& animated_nodes,
        const DirectX::XMFLOAT4X4& transform)
    {
        DirectX::XMFLOAT3 position = { 0, 0, 0 };

        // ノード取得
        const model_resource::node& node = animated_nodes.at(node_index);

        // ワールド座標設定
        DirectX::XMMATRIX M = DirectX::XMLoadFloat4x4(&node.global_transform) * DirectX::XMLoadFloat4x4(&transform);
        DirectX::XMStoreFloat3(&position, DirectX::XMVector3TransformCoord(DirectX::XMLoadFloat3(&position), M));
        return position;
    }

private:
    std::shared_ptr<model_resource> resource;
    collision collision; // コリジョン関数用変数
};