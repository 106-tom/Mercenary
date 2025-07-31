#pragma once
#include<d3d11.h>
#include<DirectXMath.h>
#include<vector>
#include<wrl.h>
#include<string>

// スプライト
class sprite
{
public:
    // 図形描画用
    sprite(ID3D11Device* device);

    // テクスチャ描画用
    sprite(ID3D11Device* device, const char* filename);
    sprite(ID3D11Device* device, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view);
    ~sprite() = default;

    // 描画処理
    void render(
        ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
        DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
        DirectX::XMFLOAT2 size,                 // サイズ(スクリーン座標)
        DirectX::XMFLOAT4 color,                // 色
        float angle,                            // 回転角(degree)
        DirectX::XMFLOAT2 tex_position,         // 左上の座標(テクセル座標)
        DirectX::XMFLOAT2 tex_size              // サイズ(テクセル座標)
    );
    
    // 描画処理（テクスチャ切り抜き指定なし）
    void render(
        ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
        DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
        DirectX::XMFLOAT2 size,                 // サイズ(スクリーン座標)
        DirectX::XMFLOAT4 color,                // 色
        float angle                             // 回転角(degree)
    );

    // 描画処理（テクスチャ切り抜き指定, 回転指定, 色指定なし）
    void render(
        ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
        DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
        DirectX::XMFLOAT2 size                  // サイズ(スクリーン座標)
    );

    // 短刑描画処理
    void render_rect(
        ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
        DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
        DirectX::XMFLOAT2 size,                 // サイズ(スクリーン座標)
        DirectX::XMFLOAT4 color                 // 色
        );

    // 文字描画処理
    void textout(
        ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
        std::string str,                                 // 表示する文字
        DirectX::XMFLOAT2 position,                      // 左上の座標(スクリーン座標)
        DirectX::XMFLOAT2 size,                          // サイズ(スクリーン座標)
        DirectX::XMFLOAT4 color                          // 色
        );

    // 座標回転
    void rotate(
        float& x, float& y, 
        float cx, float cy, 
        float cos, float sin)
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

private:
    struct vertex // 頂点情報
    {
        DirectX::XMFLOAT3 position; // 位置
        DirectX::XMFLOAT4 color;    // 色
        DirectX::XMFLOAT2 texcoord; // テクスチャ座標
    };

    D3D11_TEXTURE2D_DESC texture2d_desc; // テクスチャ2Dデスク

    Microsoft::WRL::ComPtr<ID3D11VertexShader>       vertex_shader;        // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader>        pixel_shader;         // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout>        input_layout;         // インプットレイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer>             vertex_buffer;        // 頂点バッファ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view; // シェーダーリソースビュー
};