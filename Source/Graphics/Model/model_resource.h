#pragma once

#define NOMINMAX

#include <d3d11.h>
#include <wrl.h>
#include <directxmath.h>
#include <unordered_map>
#include <filesystem>

#include "tinygltf-release/tiny_gltf.h"

// モデルリソース
class model_resource
{
    std::filesystem::path filepath;
public:
    model_resource() = default;
    virtual ~model_resource() = default;

    struct scene // シーン
    {
        std::string      name;  // 名前
        std::vector<int> nodes; // ルートノード
    };
    std::vector<scene> scenes; // シーン群

    struct node // ノード
    {
        std::string name; // 名前
        int skin{ -1 };   // ノードが参照するスキンのインデックス
        int mesh{ -1 };   // ノードが参照するノードのインデックス

        std::vector<int> children; // 子ノードのインデックス配列

        // ローカル座標
        DirectX::XMFLOAT4 rotation{ 0, 0, 0, 1 }; // 回転
        DirectX::XMFLOAT3 scale{ 1, 1, 1 };       // スケール
        DirectX::XMFLOAT3 translation{ 0, 0, 0 }; // 位置

         // グローバル座標
        DirectX::XMFLOAT4X4 global_transform{
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1
        };
    };
    std::vector<node> nodes; // ノード群

    struct buffer_view // バッファビュー
    {
        DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
        Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
        size_t stride_in_bytes{ 0 };
        size_t size_in_bytes{ 0 };
        size_t count() const
        {
            return size_in_bytes / stride_in_bytes;
        }
    };

    const int MAX_INSTNCING = 100;
    int instancing_count = 0;
    struct mesh // メッシュ
    {
        // インスタンシングの位置情報
        struct instance_data
        {
            DirectX::XMFLOAT4X4 ndc_transform;
        };
        //インスタンシングのスキン情報
        struct instance_skin_data
        {
            INT32 skin = -1;
            INT32 instansing_id = -1;
            INT32 count_joint = -1;
            INT32 max_matrices = -1;
            INT32 animation_max_data = -1;
            INT32 pad[3]{};
        };

        std::string name; // 名前
        struct primitive // プリミティブ
        {
            int                                material;            // マテリアル
            std::map<std::string, buffer_view> vertex_buffer_views; // 頂点バッファビュー
            buffer_view                        index_buffer_view;   // インデックスバッファビュー
            
            UINT instance_count = 0;
            instance_data* instances;
            Microsoft::WRL::ComPtr<ID3D11Buffer> instance_buffer;

            instance_skin_data* skin_data;
            Microsoft::WRL::ComPtr<ID3D11Buffer> skin_buffer;
        };
        std::vector<primitive> primitives; // プリミティブ群
    };
    std::vector<mesh> meshes; // メッシュ群

    struct matrices_data
    {
        std::vector<DirectX::XMFLOAT4X4> matrices;

    };
    std::vector<int> max_matrices;
    std::vector<UINT>animation_matrices_count;
    Microsoft::WRL::ComPtr<ID3D11Buffer> matrices_buffer;

    struct texture_info // テクスチャ
    {
        int index = -1; // インデックス
        int texcoord = 0;  // テクスチャ座標
    };

    struct normal_texture_info // 法線テクスチャ
    {
        int   index = -1; // インデックス
        int   texcoord = 0;  // テクスチャ座標
        float scale = 1;  // スケール
    };

    struct occlusion_texture_info // 遮蔽テクスチャ
    {
        int   index = -1; // インデックス
        int   texcoord = 0;  // テクスチャ座標
        float strength = 1;  // 遮蔽強度
    };

    struct pbr_metallic_roughness // 金属質,粗さテクスチャ
    {
        float        basecolor_factor[4] = { 1, 1, 1, 1 }; // 基本色の調整値
        texture_info base_color_texture; // 基本色テクスチャ

        float        metallic_factor = 1;       // 金属質の調整値
        float        roughness_factor = 1;       // 粗さの調整値
        texture_info metallic_roughness_texture; // 金属質,粗さテクスチャ
    };

    struct material  // マテリアル
    {
        std::string name; // 名前

        struct cbuffer // マテリアル用定数バッファ
        {
            float emissive_factor[3] = { 0, 0, 0 }; // 自己発光の調整値
            int   alpha_mode = 0;     // "OPAQUE" : 0, "MASK" : 1, "BLEND" : 2
            float alpha_cutoff = 0.5f;  // 透明値
            bool  double_sided = false; // 両面マテリアルかどうか

            pbr_metallic_roughness pbr_metallic_roughness; // 金属質,粗さテクスチャ
            normal_texture_info    normal_texture;         // 法線テクスチャ
            occlusion_texture_info occlusion_texture;      // 遮蔽テクスチャ
            texture_info           emissive_texture;       // 自己発光テクスチャ
        };
        cbuffer data; // 定数バッファデータ
    };
    std::vector<material> materials; // マテリアル群
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> material_resource_view; // マテリアル用シェーダーリソースビュー

    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader;            // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11VertexShader> instancing_vertex_shader; // インスタンシング用頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11VertexShader> shadow_vertex_shader;     // 影用頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11VertexShader> instancing_shadow_vertex_shader;     // インスタンシング影用頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader>  pixel_shader;             // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout>  input_layout;             // インプットレイアウト

    struct primitive_constants // プリミティブ用定数バッファ
    {
        DirectX::XMFLOAT4X4 world;             // ワールド座標
        int                 material{ -1 };    // マテリアル番号
        int                 has_tangent{ 0 };  // 接線情報を含むかどうか
        int                 skin{ -1 };        // スキニング情報
        int                 pad;               // パディング   
    };
    Microsoft::WRL::ComPtr<ID3D11Buffer> primitive_cbuffer; // 定数バッファ

    struct texture // テクスチャ情報
    {
        std::string name;         // 名前
        int         source{ -1 };
    };
    std::vector<texture> textures; // テクスチャ群

    struct image // イメージ
    {
        std::string name;
        int width{ -1 };
        int height{ -1 };
        int component{ -1 };
        int bits{ -1 };
        int pixel_type{ -1 };
        int buffer_view;
        std::string mime_type;
        std::string uri;
        bool as_is{ false };
    };
    std::vector<image> images; // イメージ群
    std::vector<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> texture_resource_views;

    struct skin // スキン情報
    {
        std::vector<DirectX::XMFLOAT4X4> inverse_bind_matrices;
        std::vector<int> joints;
    };
    std::vector<skin> skins; // スキン群

    struct animation // モデルアニメーション情報
    {
        std::string name; // 名前

        // アニメーションの最大時間
        float duration = 0.0f;

        // アニメーションの開始時間
        float start_time = 0.0f;

        struct channel
        {
            int sampler{ -1 };
            int target_node{ -1 };
            std::string target_path;
        };
        std::vector<channel> channels;

        struct sampler
        {
            int input{ -1 };
            int output{ -1 };
            std::string interpolation; // 補間
        };
        std::vector<sampler> samplers;

        std::unordered_map<int, std::vector<float>> timelines;                // タイムライン
        std::unordered_map<int, std::vector<DirectX::XMFLOAT3>> scales;       // スケール
        std::unordered_map<int, std::vector<DirectX::XMFLOAT4>> rotations;    // 回転
        std::unordered_map<int, std::vector<DirectX::XMFLOAT3>> translations; // 位置
    };
    std::vector<animation> animations; // アニメーション群

    std::vector<int> animation_counts;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> matrices_resource_view;

    // アニメーション再生情報
    struct animation_data
    {
        // ブレンドアニメーション用変数
        int   current_animation_index = 0;      // アニメーション番号
        int   old_animation_index = 0;          // 前回のアニメーション番号
        float current_animation_seconds = 0.0f; // 経過時間
        float animation_blend_time = 0.0f;      // ブレンドアニメーションの変化量
        float animation_blend_seconds = 0.0f;   // ブレンドアニメーションの経過時間
        bool  animation_loop_flag = true;       // アニメーションのループ再生
        bool  animation_end_flag = false;       // アニメーション再生終了フラグ
    };

    static const size_t PRIMITIVE_MAX_JOINTS = 512;
    struct primitive_joint_constants
    {
        DirectX::XMFLOAT4X4 matrices[PRIMITIVE_MAX_JOINTS];
    };
    Microsoft::WRL::ComPtr<ID3D11Buffer> primitive_joint_cbuffer;

    // ノード読み込み
    void load_nodes(const tinygltf::Model& gltf_model);

    // ノードデータ取得
    std::vector<node>& get_nodes() { return nodes; }

    // ノードインデックス取得
    int get_node_index(const char* name) const;

    // マテリアル読み込み
    void fetch_materials(ID3D11Device* device, const tinygltf::Model& gltf_model);

    // テクスチャ読み込み
    void fetch_textures(ID3D11Device* device, const tinygltf::Model& gltf_model);

    // メモリからテクスチャを読み込み
    HRESULT load_texture_from_memory(ID3D11Device* device, const void* data, size_t size, ID3D11ShaderResourceView** shader_resource_view);

    // メッシュ読み込み
    void fetch_meshes(ID3D11Device* device, const tinygltf::Model& gltf_model);

    // バッファビュー作成
    buffer_view make_buffer_view(const tinygltf::Accessor& accessor);

    // アニメーション読み込み
    void fetch_animations(const tinygltf::Model& gltf_model);

    // 姿勢情報を蓄積させる
    void cumulate_transforms(std::vector<node>& nodes);

    // 読み込み
    void load(ID3D11Device* device, const char* filename, bool instancing);

    // 準備完了設定
    bool is_ready() const { return ready; }

    // インスタンシング用アニメーション
    void instancing_animate(
        std::vector<node>& animated_nodes,
        animation_data* animation_data,
        float elapsed_time);

    bool ready = false;
private:

};