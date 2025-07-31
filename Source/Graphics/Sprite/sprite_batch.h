#pragma once
#include<d3d11.h>
#include<DirectXMath.h>
#include<vector>
#include<wrl.h>

// スプライトバッチング
class sprite_batch
{
public:
    sprite_batch(ID3D11Device* device, const char* filename, size_t max_sprites);
    ~sprite_batch() = default;
    
    // 描画実行(切り抜きサイズまで指定)
    void render(ID3D11DeviceContext* immediate_context,
        float dx, float dy, // 左上の座標
        float dw, float dh, // サイズ
        float r, float g, float b, float a, // 色
        float angle, // degree (回転角),
        float sx, float sy, // 画像切り抜き位置
        float sw, float sh // 画像切り抜きサイズ
        
    );

    // 描画実行(角度まで指定)
    void render(ID3D11DeviceContext* immediate_context,
        float dx, float dy, // 左上の座標
        float dw, float dh, // サイズ
        float r, float g, float b, float a, // 色
        float angle // degree (回転角)
    );

    // 描画実行(描画位置だけ指定)
    void render(ID3D11DeviceContext* immediate_context,
        float dx, float dy, // 左上の座標
        float dw, float dh // サイズ
    );

    // 開始処理
    void begin(
        ID3D11DeviceContext* immediate_context, 
        ID3D11PixelShader* replaced_pixel_shader = nullptr, 
        ID3D11ShaderResourceView* replaced_shader_resource_view = nullptr);

    // 終了処理
    void end(ID3D11DeviceContext* immediate_context);

private:
    // 座標回転
    inline void rotate(float& x, float& y, float cx, float cy, float cos, float sin)
    {
        x -= cx;
        y -= cy;

        // 座標を回転
        float tx{ x }, ty{ y };
        x = cos * tx + -sin * ty;
        y = sin * tx + cos * ty;

        // 中心点を加えて回転後の座標を計算
        x += cx;
        y += cy;
    }

    // 頂点情報
    struct vertex
    {
        DirectX::XMFLOAT3 position; // 位置
        DirectX::XMFLOAT4 color;    // 色
        DirectX::XMFLOAT2 texcoord; // テクスチャ位置
    };

    std::vector<vertex> vertices;     // 頂点情報群
    const size_t        max_vertices; // 最大数

    D3D11_TEXTURE2D_DESC texture2d_desc; // テクスチャ2Dデスク

    Microsoft::WRL::ComPtr<ID3D11VertexShader>       vertex_shader;        // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader>        pixel_shader;         // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout>        input_layout;         // インプットレイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer>             vertex_buffer;        // 頂点バッファ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view; // シェーダーリソースビュー
};