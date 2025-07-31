#include <functional>

#include "gltf_model.h"

#include "System/Collision/raycast.h"
#include "System/Common/misc.h"

model::model(std::shared_ptr<model_resource> resource) 
    : resource(resource)
{
}

// アニメーションブレンド
void model::blend_animations(
    std::vector<model_resource::node>& animated_nodes, 
    model_resource::animation_data* animation_data, 
    float elapsed_time, model_resource* resource)
{
    using namespace std;
    using namespace DirectX;

    function<size_t(const vector<float>&, float&, float&, bool, bool&)> indexof{
[&](const vector<float>& timelines, float& time, float& interpolation_factor, bool loopback,bool& animation_end_flag)->size_t {
   const size_t keyframe_count{ timelines.size() };
    if (time > timelines.at(keyframe_count - 1))
    {
        if (loopback)
        {
           time = fmodf(time, timelines.at(keyframe_count - 1));
        }
        else
        {
           animation_end_flag = true;
           interpolation_factor = 1.0f;
           return keyframe_count - 2;
        }
    }
    else if (time < timelines.at(0))
    {
        interpolation_factor = 0.0f;
        return 0;
    }
    size_t keyframe_index{ 0 };
    for (size_t time_index = 1; time_index < keyframe_count; ++time_index)
    {
        if (time < timelines.at(time_index))
        {
            keyframe_index = max<size_t>(0LL, time_index - 1);
            break;
        }
    }
    interpolation_factor = (time - timelines.at(keyframe_index + 0)) /
    (timelines.at(keyframe_index + 1) - timelines.at(keyframe_index + 0));
    return keyframe_index;
    } };

    //ブレンド率の計算
    float blendRate = 1.0f;

    if (animation_data->animation_blend_seconds > 0)
    {
        animation_data->animation_blend_time += elapsed_time;
        blendRate = animation_data->animation_blend_time / animation_data->animation_blend_seconds;
    }

    if (resource->animations.size() > 0)
    {
        const model_resource::animation& animation{ resource->animations.at(animation_data->current_animation_index) };
        for (vector<model_resource::animation::channel>::const_reference channel : animation.channels)
        {
            const model_resource::animation::sampler& sampler{ animation.samplers.at(channel.sampler) };
            const vector<float>& timeline{ animation.timelines.at(sampler.input) };
            if (timeline.size() == 0)
            {
                continue;
            }

            // ブレンド計算
            if (blendRate < 1.0f)
            {
                float interpolation_factor{};
                size_t keyframe_index{ timeline.size() > 1 ? indexof(timeline, animation_data->current_animation_seconds, interpolation_factor, animation_data->animation_loop_flag, animation_data->animation_end_flag) : 0 };
                if (channel.target_path == "scale")
                {
                    const vector<XMFLOAT3>& scales{ animation.scales.at(sampler.output) };
                    if (scales.size() > 1)
                    {
                        XMStoreFloat3(&animated_nodes.at(channel.target_node).scale,
                            XMVectorLerp(XMLoadFloat3(&animated_nodes.at(channel.target_node).scale),
                                XMLoadFloat3(&scales.at(keyframe_index + 1)), blendRate));
                    }
                    else
                        animated_nodes.at(channel.target_node).scale = scales.at(0);

                }
                else if (channel.target_path == "rotation")
                {

                    const vector<XMFLOAT4>& rotations{ animation.rotations.at(sampler.output) };
                    if (rotations.size() > 1)
                    {
                        XMStoreFloat4(&animated_nodes.at(channel.target_node).rotation,
                            XMQuaternionNormalize(XMQuaternionSlerp(XMLoadFloat4(&animated_nodes.at(channel.target_node).rotation),
                                XMLoadFloat4(&rotations.at(keyframe_index + 1)), blendRate)));
                    }
                    else
                        animated_nodes.at(channel.target_node).rotation = rotations.at(0);

                }
                else if (channel.target_path == "translation")
                {
                    const vector<XMFLOAT3>& translations{ animation.translations.at(sampler.output) };
                    if (translations.size() > 1)
                    {
                        XMStoreFloat3(&animated_nodes.at(channel.target_node).translation,
                            XMVectorLerp(XMLoadFloat3(&animated_nodes.at(channel.target_node).translation),
                                XMLoadFloat3(&translations.at(keyframe_index + 1)), blendRate));
                    }
                    else
                        animated_nodes.at(channel.target_node).translation = translations.at(0);

                }
            }
            // 通常の計算
            else
            {
                float interpolation_factor{};
                size_t keyframe_index{ timeline.size() > 1 ? indexof(timeline, animation_data->current_animation_seconds, interpolation_factor, animation_data->animation_loop_flag,animation_data->animation_end_flag) : 0 };
                if (channel.target_path == "scale")
                {
                    const vector<XMFLOAT3>& scales{ animation.scales.at(sampler.output) };
                    if (scales.size() > 1)
                    {
                        if (scales.size() > 1)
                        {
                            XMStoreFloat3(&animated_nodes.at(channel.target_node).scale, XMVectorLerp(XMLoadFloat3(&scales.at(keyframe_index + 0)), XMLoadFloat3(&scales.at(keyframe_index + 1)), interpolation_factor));
                        }
                        else
                        {
                            animated_nodes.at(channel.target_node).scale = scales.at(0);
                        }
                    }
                }
                else if (channel.target_path == "rotation")
                {
                    const vector<XMFLOAT4>& rotations{ animation.rotations.at(sampler.output) };
                    if (rotations.size() > 1)
                    {
                        XMStoreFloat4(&animated_nodes.at(channel.target_node).rotation,
                            XMQuaternionNormalize(XMQuaternionSlerp(XMLoadFloat4(&rotations.at(keyframe_index + 0)),
                                XMLoadFloat4(&rotations.at(keyframe_index + 1)), interpolation_factor)));
                    }
                }
                else if (channel.target_path == "translation")
                {
                    const vector<XMFLOAT3>& translations{ animation.translations.at(sampler.output) };
                    if (translations.size() > 1)
                    {
                        XMStoreFloat3(&animated_nodes.at(channel.target_node).translation,
                            XMVectorLerp(XMLoadFloat3(&translations.at(keyframe_index + 0)),
                                XMLoadFloat3(&translations.at(keyframe_index + 1)), interpolation_factor));
                    }
                }
            }
        }
        resource->cumulate_transforms(animated_nodes);
    }
    else
    {
        animated_nodes = resource->nodes;
        animation_data->animation_end_flag = true;
    }

    animation_data->current_animation_seconds += elapsed_time;
}

// インスタンス用バッファのマップ処理
void model::mapping_instancing_buffer(ID3D11DeviceContext* immediate_context)
{
    HRESULT hr = S_OK;

    D3D11_MAP map = D3D11_MAP_WRITE_DISCARD;
    D3D11_MAPPED_SUBRESOURCE mapped_buffer;

    std::function<void(int)> traverse{ [&](int node_index)->void {
    const model_resource::node& node{resource->nodes.at(node_index)};
    if (node.mesh > -1)
    {
     model_resource::mesh& mesh{ resource->meshes.at(node.mesh) };

    for (int i = 0; i < mesh.primitives.size(); ++i)
    {
        hr = immediate_context->Map(mesh.primitives[i].instance_buffer.Get(), 0, map, 0, &mapped_buffer);
        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

        mesh.primitives[i].instances = static_cast<model_resource::mesh::instance_data*>(mapped_buffer.pData);

        mesh.primitives[i].instance_count = 0;

        hr = immediate_context->Map(mesh.primitives[i].skin_buffer.Get(), 0, map, 0, &mapped_buffer);
        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

        mesh.primitives[i].skin_data = static_cast<model_resource::mesh::instance_skin_data*>(mapped_buffer.pData);
    }
    }
    for (std::vector<int>::value_type child_index : node.children)
    {
        traverse(child_index);
    }
    } };
    for (std::vector<int>::value_type node_index : resource->scenes.at(0).nodes)
    {
        traverse(node_index);
    }

    resource->instancing_count = 0;

    using namespace DirectX;
    //④ gltf_model クラスの Render メンバ関数の先頭で material_resource_view オブジェクトをバインドする
    immediate_context->PSSetShaderResources(0, 1, resource->material_resource_view.GetAddressOf());

    immediate_context->VSSetShader(resource->instancing_vertex_shader.Get(), nullptr, 0);

    //下の文と同じ
    immediate_context->IASetInputLayout(resource->input_layout.Get());
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    immediate_context->PSSetShader(resource->pixel_shader.Get(), nullptr, 0);
}

// インスタンシング用プリミティブバッファの保存
void model::save_instancing_primitive_data(
    ID3D11DeviceContext* immediate_context, 
    const DirectX::XMFLOAT4X4& world, 
    model_resource::animation_data animation_data)
{
    int mesh_count = 0;
    int count_joint = 0;

    std::function<void(int)> traverse{ [&](int node_index)->void {
    const model_resource::node& node{resource->nodes.at(node_index)};
    if (node.mesh > -1)
    {
        int count = 0;
        model_resource::mesh& mesh{ resource->meshes.at(node.mesh) };
        for (model_resource::mesh::primitive& primitive : mesh.primitives)
        {
            if (node.skin > -1)
            {
                const model_resource::skin& skin{ resource->skins.at(node.skin) };
                primitive.skin_data[primitive.instance_count].instansing_id = static_cast<int>(animation_data.current_animation_seconds * 100);
                primitive.skin_data[primitive.instance_count].count_joint = count_joint;
                primitive.skin_data[primitive.instance_count].max_matrices = resource->max_matrices[animation_data.current_animation_index];
                primitive.skin_data[primitive.instance_count].animation_max_data = resource->animation_matrices_count[animation_data.current_animation_index];
                count = (int)skin.joints.size();
            }
            primitive.skin_data[primitive.instance_count].skin = node.skin;

            XMStoreFloat4x4(&primitive.instances[primitive.instance_count].ndc_transform,
                XMLoadFloat4x4(&node.global_transform) * XMLoadFloat4x4(&world));

            primitive.instance_count++;
        }
        mesh_count++;
        count_joint += count;
    }

    for (std::vector<int>::value_type child_index : node.children)
    {
        traverse(child_index);
    }
    } };
    for (std::vector<int>::value_type node_index : resource->scenes.at(0).nodes)
    {
        traverse(node_index);
    }

    resource->instancing_count++;
}

// 通常描画処理
void model::render(
    ID3D11DeviceContext* immediate_context,
    const DirectX::XMFLOAT4X4& world, 
    const std::vector<model_resource::node>& animated_nodes,
    bool is_shadow)
{
    using namespace DirectX;

    const std::vector<model_resource::node>& nodes{ animated_nodes.size() > 0 ? animated_nodes : resource->nodes };

    immediate_context->PSSetShaderResources(0, 1, resource->material_resource_view.GetAddressOf());
    if (is_shadow)
    {
        immediate_context->VSSetShader(resource->shadow_vertex_shader.Get(), nullptr, 0);
    }
    else
    {
        immediate_context->VSSetShader(resource->vertex_shader.Get(), nullptr, 0);
    }
    immediate_context->PSSetShader(resource->pixel_shader.Get(), nullptr, 0);
    immediate_context->IASetInputLayout(resource->input_layout.Get());
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    std::function<void(int)> traverse{ [&](int node_index)->void {
    const model_resource::node& node{nodes.at(node_index)};

    if (node.skin > -1)
    {
        const model_resource::skin& skin{ resource->skins.at(node.skin) };
        model_resource::primitive_joint_constants primitive_joint_data{};
        for (size_t joint_index = 0; joint_index < skin.joints.size(); ++joint_index)
        {
            XMStoreFloat4x4(&primitive_joint_data.matrices[joint_index],
                XMLoadFloat4x4(&skin.inverse_bind_matrices.at(joint_index)) *
                XMLoadFloat4x4(&animated_nodes.at(skin.joints.at(joint_index)).global_transform) *
                XMMatrixInverse(NULL, XMLoadFloat4x4(&node.global_transform))
            );
        }
        immediate_context->UpdateSubresource(resource->primitive_joint_cbuffer.Get(), 0, 0, &primitive_joint_data, 0, 0);
        immediate_context->VSSetConstantBuffers(2, 1, resource->primitive_joint_cbuffer.GetAddressOf());
    }

    if (node.mesh > -1)
    {
        const model_resource::mesh& mesh{ resource->meshes.at(node.mesh) };
        for (std::vector<model_resource::mesh::primitive>::const_reference primitive : mesh.primitives)
        {
            ID3D11Buffer* vertex_buffers[]{
                primitive.vertex_buffer_views.at("POSITION").buffer.Get(),
                primitive.vertex_buffer_views.at("NORMAL").buffer.Get(),
                primitive.vertex_buffer_views.at("TANGENT").buffer.Get(),
                primitive.vertex_buffer_views.at("TEXCOORD_0").buffer.Get(),
                primitive.vertex_buffer_views.at("JOINTS_0").buffer.Get(),
                primitive.vertex_buffer_views.at("WEIGHTS_0").buffer.Get(),
            };
            UINT strides[]{
                static_cast<UINT>(primitive.vertex_buffer_views.at("POSITION").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("NORMAL").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("TANGENT").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("TEXCOORD_0").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("JOINTS_0").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("WEIGHTS_0").stride_in_bytes),
            };
            UINT offsets[_countof(vertex_buffers)]{ 0 };
            immediate_context->IASetVertexBuffers(0, _countof(vertex_buffers), vertex_buffers, strides, offsets);
            immediate_context->IASetIndexBuffer(primitive.index_buffer_view.buffer.Get(),
                primitive.index_buffer_view.format, 0);

            model_resource::primitive_constants primitive_data{};
            primitive_data.material = primitive.material;
            primitive_data.has_tangent = primitive.vertex_buffer_views.at("TANGENT").buffer != NULL;
            primitive_data.skin = node.skin;
            XMStoreFloat4x4(&primitive_data.world,
                XMLoadFloat4x4(&node.global_transform) * XMLoadFloat4x4(&world));
           
            immediate_context->UpdateSubresource(resource->primitive_cbuffer.Get(), 0, 0, &primitive_data, 0, 0);
            immediate_context->VSSetConstantBuffers(0, 1, resource->primitive_cbuffer.GetAddressOf());
            immediate_context->PSSetConstantBuffers(0, 1, resource->primitive_cbuffer.GetAddressOf());

            const model_resource::material& material{ resource->materials.at(primitive.material) };
            const int texture_indices[]
            {
                material.data.pbr_metallic_roughness.base_color_texture.index,
                material.data.pbr_metallic_roughness.metallic_roughness_texture.index,
                material.data.normal_texture.index,
                material.data.emissive_texture.index,
                material.data.occlusion_texture.index,
            };
            ID3D11ShaderResourceView* null_shader_resource_view{};
            std::vector<ID3D11ShaderResourceView*> shader_resource_views(_countof(texture_indices));
            for (int texture_index = 0; texture_index < shader_resource_views.size(); ++texture_index)
            {
                shader_resource_views.at(texture_index) = texture_indices[texture_index] > -1 ?
                    resource->texture_resource_views.at(resource->textures.at(texture_indices[texture_index]).source).Get() :
                    null_shader_resource_view;
            }
            immediate_context->PSSetShaderResources(1, static_cast<UINT>(shader_resource_views.size()),
                shader_resource_views.data());

            immediate_context->DrawIndexed(static_cast<UINT>(primitive.index_buffer_view.count()), 0, 0);
        }
    }

    for (std::vector<int>::value_type child_index : node.children)
    {
        traverse(child_index);
    }
} };
    
    for (std::vector<int>::value_type node_index : resource->scenes.at(0).nodes)
    {
        traverse(node_index);
    }
}

// インスタンシング描画
void model::render(
    ID3D11DeviceContext* immediate_context,
    ID3D11Buffer* world_matrices_buffer,
    const std::vector<model_resource::node>& animated_nodes,
    UINT instancing_count, 
    UINT start_instance_location)
{
    using namespace DirectX;

    const std::vector<model_resource::node>& nodes{ animated_nodes.size() > 0 ? animated_nodes : resource->nodes };

    immediate_context->PSSetShaderResources(0, 1, resource->material_resource_view.GetAddressOf());

    immediate_context->VSSetShader(resource->vertex_shader.Get(), nullptr, 0);
    immediate_context->PSSetShader(resource->pixel_shader.Get(), nullptr, 0);
    immediate_context->IASetInputLayout(resource->input_layout.Get());
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    std::function<void(int)> traverse{ [&](int node_index)->void {
    const model_resource::node& node{nodes.at(node_index)};

    if (node.skin > -1)
    {
        const model_resource::skin& skin{ resource->skins.at(node.skin) };
        model_resource::primitive_joint_constants primitive_joint_data{};
        for (size_t joint_index = 0; joint_index < skin.joints.size(); ++joint_index)
        {
            XMStoreFloat4x4(&primitive_joint_data.matrices[joint_index],
                XMLoadFloat4x4(&skin.inverse_bind_matrices.at(joint_index)) *
                XMLoadFloat4x4(&animated_nodes.at(skin.joints.at(joint_index)).global_transform) *
                XMMatrixInverse(NULL, XMLoadFloat4x4(&node.global_transform))
            );
        }
        immediate_context->UpdateSubresource(resource->primitive_joint_cbuffer.Get(), 0, 0, &primitive_joint_data, 0, 0);
        immediate_context->VSSetConstantBuffers(2, 1, resource->primitive_joint_cbuffer.GetAddressOf());
    }

    if (node.mesh > -1)
    {
        const model_resource::mesh& mesh{ resource->meshes.at(node.mesh) };
        for (std::vector<model_resource::mesh::primitive>::const_reference primitive : mesh.primitives)
        {
            ID3D11Buffer* vertex_buffers[]{
                primitive.vertex_buffer_views.at("POSITION").buffer.Get(),
                primitive.vertex_buffer_views.at("NORMAL").buffer.Get(),
                primitive.vertex_buffer_views.at("TANGENT").buffer.Get(),
                primitive.vertex_buffer_views.at("TEXCOORD_0").buffer.Get(),
                primitive.vertex_buffer_views.at("JOINTS_0").buffer.Get(),
                primitive.vertex_buffer_views.at("WEIGHTS_0").buffer.Get(),
                world_matrices_buffer
            };
            UINT strides[]{
                static_cast<UINT>(primitive.vertex_buffer_views.at("POSITION").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("NORMAL").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("TANGENT").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("TEXCOORD_0").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("JOINTS_0").stride_in_bytes),
                static_cast<UINT>(primitive.vertex_buffer_views.at("WEIGHTS_0").stride_in_bytes),
                sizeof(DirectX::XMFLOAT4X4),
                //sizeof(DirectX::XMFLOAT4X4)
            };
            UINT offsets[_countof(vertex_buffers)]{ 0 };
            immediate_context->IASetVertexBuffers(0, _countof(vertex_buffers), vertex_buffers, strides, offsets);
            immediate_context->IASetIndexBuffer(primitive.index_buffer_view.buffer.Get(),
                primitive.index_buffer_view.format, 0);

            model_resource::primitive_constants primitive_data{};
            primitive_data.material = primitive.material;
            primitive_data.has_tangent = primitive.vertex_buffer_views.at("TANGENT").buffer != NULL;
            primitive_data.skin = node.skin;
            primitive_data.world = node.global_transform;
            immediate_context->UpdateSubresource(resource->primitive_cbuffer.Get(), 0, 0, &primitive_data, 0, 0);
            immediate_context->VSSetConstantBuffers(0, 1, resource->primitive_cbuffer.GetAddressOf());
            immediate_context->PSSetConstantBuffers(0, 1, resource->primitive_cbuffer.GetAddressOf());

            const model_resource::material& material{ resource->materials.at(primitive.material) };
            const int texture_indices[]
            {
                material.data.pbr_metallic_roughness.base_color_texture.index,
                material.data.pbr_metallic_roughness.metallic_roughness_texture.index,
                material.data.normal_texture.index,
                material.data.emissive_texture.index,
                material.data.occlusion_texture.index,
            };
            ID3D11ShaderResourceView* null_shader_resource_view{};
            std::vector<ID3D11ShaderResourceView*> shader_resource_views(_countof(texture_indices));
            for (int texture_index = 0; texture_index < shader_resource_views.size(); ++texture_index)
            {
                shader_resource_views.at(texture_index) = texture_indices[texture_index] > -1 ?
                    resource->texture_resource_views.at(resource->textures.at(texture_indices[texture_index]).source).Get() :
                    null_shader_resource_view;
            }
            immediate_context->PSSetShaderResources(1, static_cast<UINT>(shader_resource_views.size()),
                shader_resource_views.data());

            immediate_context->DrawIndexedInstanced(static_cast<UINT>(primitive.index_buffer_view.count()), instancing_count, 0, 0, start_instance_location);
        }
    }

    for (std::vector<int>::value_type child_index : node.children)
    {
        traverse(child_index);
    }
} };

    for (std::vector<int>::value_type node_index : resource->scenes.at(0).nodes)
    {
        traverse(node_index);
    }
}

// インスタンシング描画
void model::instancing_render(ID3D11DeviceContext* immediate_context)
{
    immediate_context->VSSetShader(resource->instancing_vertex_shader.Get(), nullptr, 0);

    std::function<void(int)> traverse{ [&](int node_index)->void {
    const model_resource::node& node{resource->nodes.at(node_index)};
    if (node.mesh > -1)
    {
    const model_resource::mesh& mesh{ resource->meshes.at(node.mesh) };

    for (std::vector<model_resource::mesh::primitive>::const_reference primitive : mesh.primitives)
    {
        immediate_context->Unmap(primitive.skin_buffer.Get(), 0);
        immediate_context->Unmap(primitive.instance_buffer.Get(), 0);

        ID3D11Buffer* vertex_buffers[]{
            primitive.vertex_buffer_views.at("POSITION").buffer.Get(),
            primitive.vertex_buffer_views.at("NORMAL").buffer.Get(),
            primitive.vertex_buffer_views.at("TANGENT").buffer.Get(),
            primitive.vertex_buffer_views.at("TEXCOORD_0").buffer.Get(),
            primitive.vertex_buffer_views.at("JOINTS_0").buffer.Get(),
            primitive.vertex_buffer_views.at("WEIGHTS_0").buffer.Get(),
            primitive.instance_buffer.Get(),
            primitive.skin_buffer.Get()
        };
        UINT strides[]{  //順番がスロット番号になる
            static_cast<UINT>(primitive.vertex_buffer_views.at("POSITION").stride_in_bytes),
            static_cast<UINT>(primitive.vertex_buffer_views.at("NORMAL").stride_in_bytes),
            static_cast<UINT>(primitive.vertex_buffer_views.at("TANGENT").stride_in_bytes),
            static_cast<UINT>(primitive.vertex_buffer_views.at("TEXCOORD_0").stride_in_bytes),
            static_cast<UINT>(primitive.vertex_buffer_views.at("JOINTS_0").stride_in_bytes),
            static_cast<UINT>(primitive.vertex_buffer_views.at("WEIGHTS_0").stride_in_bytes),
            static_cast<UINT>(sizeof(model_resource::mesh::instance_data)),
            static_cast<UINT>(sizeof(model_resource::mesh::instance_skin_data))
        };

        UINT offsets[_countof(vertex_buffers)]{};
        immediate_context->IASetVertexBuffers(0, _countof(vertex_buffers), vertex_buffers, strides, offsets);
        immediate_context->IASetIndexBuffer(primitive.index_buffer_view.buffer.Get(),
            primitive.index_buffer_view.format, 0);

        const model_resource::material& material{ resource->materials.at(primitive.material) };
        const int texture_indices[]
        {
            material.data.pbr_metallic_roughness.base_color_texture.index,
              material.data.pbr_metallic_roughness.metallic_roughness_texture.index,
              material.data.normal_texture.index,
              material.data.emissive_texture.index,
              material.data.occlusion_texture.index,
        };

        model_resource::primitive_constants primitive_data{};
        primitive_data.material = primitive.material;
        primitive_data.has_tangent = primitive.vertex_buffer_views.at("TANGENT").buffer != NULL;
        primitive_data.skin = node.skin;
        XMStoreFloat4x4(&primitive_data.world,
            XMLoadFloat4x4(&node.global_transform));

        ID3D11ShaderResourceView* null_shader_resource_view{};
        std::vector<ID3D11ShaderResourceView*> shader_resource_views(_countof(texture_indices));
        for (int texture_index = 0; texture_index < shader_resource_views.size(); ++texture_index)
        {
            shader_resource_views.at(texture_index) = texture_indices[texture_index] > -1 ?
                resource->texture_resource_views.at(resource->textures.at(texture_indices[texture_index]).source).Get() :
                null_shader_resource_view;
        }
        immediate_context->PSSetShaderResources(1, static_cast<UINT>(shader_resource_views.size()),
            shader_resource_views.data());
        if (resource->matrices_resource_view != nullptr)
        {
            immediate_context->VSSetShaderResources(40, 1,
                resource->matrices_resource_view.GetAddressOf());
        }

        immediate_context->UpdateSubresource(resource->primitive_cbuffer.Get(), 0, 0, &primitive_data, 0, 0);
        immediate_context->VSSetConstantBuffers(0, 1, resource->primitive_cbuffer.GetAddressOf());
        immediate_context->PSSetConstantBuffers(0, 1, resource->primitive_cbuffer.GetAddressOf());

    immediate_context->DrawIndexedInstanced(static_cast<UINT>(primitive.index_buffer_view.count()), primitive.instance_count, 0, 0, 0);
    }
    }
    for (std::vector<int>::value_type child_index : node.children)
    {
        traverse(child_index);
    }
    } };
    for (std::vector<int>::value_type node_index : resource->scenes.at(0).nodes)
    {
        traverse(node_index);
    }
}