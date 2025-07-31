#include <sstream>
#include <WICTextureLoader.h>

#include "sprite_batch.h"
#include "Graphics/Common/gpu_resource.h"

#include "System/Common/misc.h"

sprite_batch::sprite_batch(ID3D11Device* device, const char* filename,size_t max_sprites)
    : max_vertices(max_sprites * 4)
{
    HRESULT hr{ S_OK };

    std::unique_ptr<vertex[]> vertices{ std::make_unique<vertex[]>(max_vertices) };

    // 頂点バッファオブジェクトの生成
    D3D11_BUFFER_DESC buffer_desc{};
    buffer_desc.ByteWidth = sizeof(vertex) * max_vertices;
    buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
    buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    buffer_desc.MiscFlags = 0;
    buffer_desc.StructureByteStride = 0;

    D3D11_SUBRESOURCE_DATA subresource_data{};
    subresource_data.pSysMem = vertices.get();
    subresource_data.SysMemPitch = 0;
    subresource_data.SysMemSlicePitch = 0;

    hr = device->CreateBuffer(&buffer_desc, &subresource_data, vertex_buffer.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // 頂点シェーダーオブジェクトの生成
    const char* vs_cso_name{ "Asset/Shader/sprite_vs.cso" };
    const char* ps_cso_name("Asset/Shader/sprite_ps.cso");

    // 入力レイアウト要素の生成
    D3D11_INPUT_ELEMENT_DESC input_element_desc[]
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
          D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
          D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
          D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };

    // 頂点シェーダー作成
    gpu_resource::create_vs_from_cso(
        device, 
        vs_cso_name, 
        vertex_shader.GetAddressOf(), 
        input_layout.GetAddressOf(),
        input_element_desc, 
        _countof(input_element_desc));
    // ピクセルシェーダー作成
    gpu_resource::create_ps_from_cso(
        device, 
        ps_cso_name, 
        pixel_shader.GetAddressOf());
   
    // テクスチャ読み込み
    gpu_resource::load_texture(device, filename, shader_resource_view.GetAddressOf(), &texture2d_desc);
}

// 描画実行(テクセル座標まで指定)
void sprite_batch::render(
    ID3D11DeviceContext* immediate_context,
    float dx, float dy,
    float dw, float dh,
    float r, float g, float b, float a,
    float angle,
    float sx, float sy, float sw, float sh)
{
    //　スクリーン(ビューポート)のサイズを取得する
    D3D11_VIEWPORT viewport{};
    UINT num_viewports{ 1 };
    immediate_context->RSGetViewports(&num_viewports, &viewport); // レンダリングパイプラインで使われるビューポートの配列を取得

     //renderメンバ関数の引数から短形の各頂点の位置(スクリーン座標系)を計算する
    // (x0, y0) *----* (x1, y1) 
    //          |   /|
    //          |  / |
    //          | /  |
    //          |/   |
    // (x2, y2) *----* (x3, y3)
    
    // left-top
    float x0{ dx };
    float y0{ dy };
    // right-top
    float x1{ dx + dw };
    float y1{ dy };
    // left-bottom
    float x2{ dx };
    float y2{ dy + dh };
    // right-bottom
    float x3{ dx + dw };
    float y3{ dy + dh };

    float cx = dx + dw * 0.5f;
    float cy = dy + dh * 0.5f;

    float cos{ cosf(DirectX::XMConvertToRadians(angle)) };
    float sin{ sinf(DirectX::XMConvertToRadians(angle)) };

    rotate(dx, dy, cx, cy, cos, sin);
    rotate(dx, dy, cx, cy, cos, sin);
    rotate(dx, dy, cx, cy, cos, sin);
    rotate(dx, dy, cx, cy, cos, sin);

    // NDC変換
    x0 = 2.0f * x0 / viewport.Width - 1.0f;
    y0 = 1.0f - 2.0f * y0 / viewport.Height;

    x1 = 2.0f * x1 / viewport.Width - 1.0f;
    y1 = 1.0f - 2.0f * y1 / viewport.Height;

    x2 = 2.0f * x2 / viewport.Width - 1.0f;
    y2 = 1.0f - 2.0f * y2 / viewport.Height;

    x3 = 2.0f * x3 / viewport.Width - 1.0f;
    y3 = 1.0f - 2.0f * y3 / viewport.Height;

    // テクセル座標系からUV座標系への座標変換を行う 
    // テクセル座標系(画像やテクスチャを構成する最小の単位であるテクセルに対する座標系)
    // UV座標系(テクスチャや画像を正規化された実数値の範囲で表現する座標系 0.0 ~ 1.0の範囲)
    float u0{ sx / texture2d_desc.Width };
    float v0{ sy / texture2d_desc.Height };
    float u1{ (sx + sw) / texture2d_desc.Width };
    float v1{ (sy + sh) / texture2d_desc.Height };

    vertices.push_back({ { x0, y0, 0 }, { r, g, b, a }, { u0, v0 } });
    vertices.push_back({ { x1, y1, 0 }, { r, g, b, a }, { u1, v0 } });
    vertices.push_back({ { x2, y2, 0 }, { r, g, b, a }, { u0, v1 } });
    vertices.push_back({ { x3, y3, 0 }, { r, g, b, a }, { u1, v1 } });
}

// 描画実行(角度まで指定)
void sprite_batch::render(
    ID3D11DeviceContext* immediate_context,
    float dx, float dy,
    float dw, float dh,
    float r, float g, float b, float a,
    float angle
)
{
    render(immediate_context, dx, dy, dw, dh, r, g, b, a, angle, 
        0.0f, 0.0f, texture2d_desc.Width, texture2d_desc.Height);
}

// (描画位置だけ指定)
void sprite_batch::render(
    ID3D11DeviceContext* immediate_context,
    float dx, float dy,
    float dw, float dh
)
{
    render(immediate_context, dx, dy, dw, dh,
        1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, texture2d_desc.Width, texture2d_desc.Height);
}

// 開始処理
void sprite_batch::begin(ID3D11DeviceContext* immediate_context, ID3D11PixelShader* replaced_pixel_shader, ID3D11ShaderResourceView* replaced_shader_resource_view)
{
    // 頂点情報クリア
    vertices.clear();

    // 頂点シェーダー設定
    immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
    // ピクセルシェーダー設定(replaced_pixel_shaderがある場合はピクセルシェーダーを変更)
    replaced_pixel_shader ? immediate_context->PSSetShader(replaced_pixel_shader, nullptr, 0) 
                          : immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);
    // 変更したいシェーダーリソースビューがある場合
    if (replaced_shader_resource_view)
    {
        HRESULT hr{ S_OK };
        // テクスチャ取得
        Microsoft::WRL::ComPtr<ID3D11Resource> resource;
        replaced_shader_resource_view->GetResource(resource.GetAddressOf());

        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2d;
        hr = resource->QueryInterface<ID3D11Texture2D>(texture2d.GetAddressOf());
        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

        texture2d->GetDesc(&texture2d_desc);

        // シェーダーリソース設定
        immediate_context->PSSetShaderResources(0, 1, &replaced_shader_resource_view);
    }
    else
    {
        // シェーダーリソース設定
        immediate_context->PSSetShaderResources(0, 1, shader_resource_view.GetAddressOf());
    }
}

// 終了処理
void sprite_batch::end(ID3D11DeviceContext* immediate_context)
{
    // 計算結果で頂点バッファオブジェクトを更新する
    HRESULT hr{ S_OK };
    D3D11_MAPPED_SUBRESOURCE mapped_subresource{};
    hr = immediate_context->Map(vertex_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    size_t vertex_count = vertices.size();
    _ASSERT_EXPR(max_vertices >= vertex_count, "Buffer overflow");
    vertex* data{ reinterpret_cast<vertex*>(mapped_subresource.pData) };
    if (data != nullptr)
    {
        const vertex* p = vertices.data();
        memcpy_s(data, max_vertices * sizeof(vertex), p, vertex_count * sizeof(vertex));
    }
    immediate_context->Unmap(vertex_buffer.Get(), 0); 

    // 頂点バッファのバインド
    UINT stride{ sizeof(vertex) };
    UINT offset{ 0 };
    immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);

    // プリミティブトポロジー設定
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    // インプットレイアウト設定
    immediate_context->IASetInputLayout(input_layout.Get());

    // 描画
    immediate_context->Draw(static_cast<UINT>(vertex_count), 0);

    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    shader_resource_view.Get()->GetResource(resource.GetAddressOf());

    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2d;
    hr = resource->QueryInterface<ID3D11Texture2D>(texture2d.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    texture2d->GetDesc(&texture2d_desc);
}