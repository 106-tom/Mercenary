#include "fullscreen_quad.h"

#include "Graphics/Common/gpu_resource.h"

#include "System/Common/misc.h"

fullscreen_quad::fullscreen_quad(ID3D11Device* device)
{
    // 頂点シェーダー作成
    gpu_resource::create_vs_from_cso(
        device, 
        "Asset/Shader/fullscreen_quad_vs.cso", 
        vertex_shader.ReleaseAndGetAddressOf(),
        nullptr, 
        nullptr, 
        0);
    // ピクセルシェーダー作成
    gpu_resource::create_ps_from_cso(
        device, 
        "Asset/Shader/fullscreen_quad_ps.cso", 
        pixel_shader.ReleaseAndGetAddressOf());
}

// 描画処理
void fullscreen_quad::render(
    ID3D11DeviceContext* immediate_context,
    ID3D11ShaderResourceView** shader_resource_view, 
    uint32_t start_slot, 
    uint32_t num_views,
    ID3D11PixelShader* replaced_pixel_shader)
{
    // 頂点バッファ設定
    immediate_context->IASetVertexBuffers(0, 0, nullptr, nullptr, nullptr);
    // プリミティブトポロジー設定
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    // インプットレイアウト設定
    immediate_context->IASetInputLayout(nullptr);

    // 頂点シェーダー設定(replaced_pixel_shaderがあれば交換)
    immediate_context->VSSetShader(vertex_shader.Get(), 0, 0);
    // ピクセルシェーダー設定
    replaced_pixel_shader ? immediate_context->PSSetShader(replaced_pixel_shader, 0, 0) :
        immediate_context->PSSetShader(pixel_shader.Get(), 0, 0);
    immediate_context->PSSetShaderResources(start_slot, num_views, shader_resource_view);
    
    // 描画
    immediate_context->Draw(4, 0);
}