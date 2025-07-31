#pragma once

#include <d3d11.h>
#include <wrl.h>
#include <cstdint>
#include <directxmath.h>

// オフスクリーン描画
class fullscreen_quad
{
public:
    fullscreen_quad(ID3D11Device* device);
    virtual ~fullscreen_quad() = default;

    // 描画処理
    void render(
        ID3D11DeviceContext* immediate_contextbool, 
        ID3D11ShaderResourceView** shader_resouce_view,
        uint32_t start_slot, 
        uint32_t num_views, 
        ID3D11PixelShader* replaced_pixel_shader = nullptr);

private:
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader; // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader>  pixel_shader;  // ピクセルシェーダー
};