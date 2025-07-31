#include <sstream>
#include <functional>
#include <WICTextureLoader.h>
#include <future>

#include "sprite.h"
#include "Graphics/Common/gpu_resource.h"
#include "Graphics/Common/graphics.h"

#include "System/Common/misc.h"

sprite::sprite(ID3D11Device* device) : sprite(device, nullptr)
{
}

sprite::sprite(ID3D11Device* device, const char* filename)
{
    // 頂点情報のセット
    vertex vertices[]
    {
        { {-1, +1, 0},{ 0, 1, 1, 1 },{ 0, 0 } },
        { {+1, +1, 0},{ 1, 0, 1, 1 },{ 1, 0 } },
        { {-1, -1, 0},{ 1, 1, 0, 1 },{ 0, 1 } },
        { {+1, -1, 0},{ 1, 1, 1, 0 },{ 1, 1 } },
    };

    HRESULT hr{ S_OK };

    // 頂点バッファオブジェクトの生成
    D3D11_BUFFER_DESC buffer_desc{};
    buffer_desc.ByteWidth = sizeof(vertices); // バッファのサイズ
    buffer_desc.Usage = D3D11_USAGE_DYNAMIC; // バッファの読み取りと書き込み方法を特定
    buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER; // バッファをパイプラインにバインドする方法を特定
    buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE; // CPUアクセスフラグ(アクセスが必要ない場合は0) D3D11_CPU_ACCESS_WRITEはCPU書き込みのフラグ
    buffer_desc.MiscFlags = 0; // その他のフラグまたは未使用の場合は0
    buffer_desc.StructureByteStride = 0; // バッファーが構造化バッファーを表す場合のバッファー構造内の各要素のサイズ

    D3D11_SUBRESOURCE_DATA subresource_data{}; // サブリソースを初期化するためのデータ
    subresource_data.pSysMem = vertices; // 初期化データへのポインタ
    subresource_data.SysMemPitch = 0; // テクスチャの1行の先頭から次の行までの距離(バイト単位)
    subresource_data.SysMemSlicePitch = 0; // 1つの深度レベルの先頭から次の深さレベルまでの距離(バイト単位)

    hr = device->CreateBuffer(&buffer_desc, &subresource_data, vertex_buffer.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // 頂点シェーダーオブジェクトの生成
    const char* vs_cso_name{ "Asset/Shader/sprite_vs.cso" };

    const char* ps_cso_name{};
    
    filename ? ps_cso_name = "Asset/Shader/sprite_ps.cso" : ps_cso_name = "Asset/Shader/sprite_rect_ps.cso";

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

    gpu_resource::create_vs_from_cso(device, vs_cso_name, vertex_shader.GetAddressOf(), input_layout.GetAddressOf(),
                                 input_element_desc, _countof(input_element_desc));
    gpu_resource::create_ps_from_cso(device, ps_cso_name, pixel_shader.GetAddressOf());

    // ファイルがあればロードする
    if (filename)
    {
        std::lock_guard<std::mutex> lock(graphics::instance().get_mutex());
        gpu_resource::load_texture(device, filename, shader_resource_view.GetAddressOf(), &texture2d_desc);
    }
}

void sprite::render(
    ID3D11DeviceContext* immediate_context,
    DirectX::XMFLOAT2 position,     // 左上の座標(スクリーン座標)
    DirectX::XMFLOAT2 size,         // サイズ(スクリーン座標)
    DirectX::XMFLOAT4 color,        // 色
    float angle,                    // 回転角(degree)
    DirectX::XMFLOAT2 tex_position, // 左上の座標(テクセル座標)
    DirectX::XMFLOAT2 tex_size      // サイズ(テクセル座標)
)
{
    //　スクリーン(ビューポート)のサイズを取得する
    D3D11_VIEWPORT viewport{};
    UINT num_viewports{ 1 };
    immediate_context->RSGetViewports(&num_viewports, &viewport); // レンダリングパイプラインで使われるビューポートの配列を取得

    // スクリーン座標
    // left-top
    float x0{ position.x };
    float y0{ position.y };
    // right-top
    float x1{ position.x + size.x };
    float y1{ position.y };
    // left-bottom
    float x2{ position.x };
    float y2{ position.y + size.y };
    // right-bottom
    float x3{ position.x + size.x };
    float y3{ position.y + size.y };
    
    // UV座標
    // left-top
    float u0{ tex_position.x };
    float v0{ tex_position.y };
    // right-top
    float u1{ tex_position.x + tex_size.x };
    float v1{ tex_position.y };
    // left-bottom
    float u2{ tex_position.x };
    float v2{ tex_position.y + tex_size.y };
    // right-bottom
    float u3{ tex_position.x + tex_size.x };
    float v3{ tex_position.y + tex_size.y };

    // 画像の中心位置
    float center_position_x = position.x + size.x * 0.5f;
    float center_position_y = position.y + size.y * 0.5f;

    float cos{ cosf(DirectX::XMConvertToRadians(angle)) };
    float sin{ sinf(DirectX::XMConvertToRadians(angle)) };

    rotate(x0, y0, center_position_x, center_position_y, cos, sin);
    rotate(x1, y1, center_position_x, center_position_y, cos, sin);
    rotate(x2, y2, center_position_x, center_position_y, cos, sin);
    rotate(x3, y3, center_position_x, center_position_y, cos, sin);

    // テクセル座標系からUV座標系への座標変換を行う 
    // テクセル座標系(画像やテクスチャを構成する最小の単位であるテクセルに対する座標系)
    
    // UV座標系(テクスチャや画像を正規化された実数値の範囲で表現する座標系 0.0 ~ 1.0の範囲)
    tex_size.x = texture2d_desc.Width;
    tex_size.y = texture2d_desc.Height;

    u0 = (u0 + 0.5f) / tex_size.x;
    v0 = (v0 + 0.5f) / tex_size.y;

    u1 = (u1 + 0.5f) / tex_size.x;
    v1 = (v1 + 0.5f) / tex_size.y;

    u2 = (u2 + 0.5f) / tex_size.x;
    v2 = (v2 + 0.5f) / tex_size.y;

    u3 = (u3 + 0.5f) / tex_size.x;
    v3 = (v3 + 0.5f) / tex_size.y;

    // スクリーン座標からNDC座標への変換
    x0 = 2.0f * x0 / viewport.Width - 1.0f;
    y0 = 1.0f - 2.0f * y0 / viewport.Height;

    x1 = 2.0f * x1 / viewport.Width - 1.0f;
    y1 = 1.0f - 2.0f * y1 / viewport.Height;

    x2 = 2.0f * x2 / viewport.Width - 1.0f;
    y2 = 1.0f - 2.0f * y2 / viewport.Height;

    x3 = 2.0f * x3 / viewport.Width - 1.0f;
    y3 = 1.0f - 2.0f * y3 / viewport.Height;

    // 計算結果で頂点バッファオブジェクトを更新する
    HRESULT hr{ S_OK };
    D3D11_MAPPED_SUBRESOURCE mapped_subresource{};
    hr = immediate_context->Map(vertex_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    vertex* vertices{ reinterpret_cast<vertex*>(mapped_subresource.pData) }; // vertex型のデータを格納するためのポインタ変数

    // 頂点バッファに対する書き込み
    // 頂点バッファの各要素に値を設定することで、描画する図形の形状や色を指定することができる
    if (vertices != nullptr)
    {
        vertices[0].position = { x0, y0, 0 };
        vertices[1].position = { x1, y1, 0 };
        vertices[2].position = { x2, y2, 0 };
        vertices[3].position = { x3, y3, 0 };
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = color;

        // テクスチャ座標を頂点バッファにセット
        vertices[0].texcoord = { u0, v0 };
        vertices[1].texcoord = { u1, v1 };
        vertices[2].texcoord = { u2, v2 };
        vertices[3].texcoord = { u3, v3 };
    }

    immediate_context->Unmap(vertex_buffer.Get(), 0);

    // 頂点バッファのバインド
    UINT stride{ sizeof(vertex) };
    UINT offset{ 0 };
    immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);

    // プリミティブタイプおよびデータの順序に関する情報のバインド(どんな形にするか)
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    // 入力レイアウトオブジェクトのバインド
    immediate_context->IASetInputLayout(input_layout.Get());

    // シェーダーのバインド
    immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
    immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);

    // シェーダーリソースのバインド
    immediate_context->PSSetShaderResources(0, 1, shader_resource_view.GetAddressOf());

    // プリミティブの描画
    immediate_context->Draw(4, 0);
}

void sprite::render(
    ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
    DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
    DirectX::XMFLOAT2 size,                 // サイズ(スクリーン座標)
    DirectX::XMFLOAT4 color,                // 色
    float angle                             // 回転角(degree)
    )
{
    render(
        immediate_context, 
        position,
        size, 
        color, 
        angle,
        { 0.0f, 0.0f },
        { static_cast<float>(texture2d_desc.Width), static_cast<float>(texture2d_desc.Height) });
}

void sprite::render(
    ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
    DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
    DirectX::XMFLOAT2 size                  // サイズ(スクリーン座標)
)
{
    render(
        immediate_context,
        position,
        size,
        { 1.0f, 1.0f, 1.0f, 1.0f },
        0.0f,
        { 0.0f, 0.0f },
        { static_cast<float>(texture2d_desc.Width), static_cast<float>(texture2d_desc.Height) });
}

// 短形描画
void sprite::render_rect(
    ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
    DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
    DirectX::XMFLOAT2 size,                 // サイズ(スクリーン座標)
    DirectX::XMFLOAT4 color                 // 色
)
{
    //　スクリーン(ビューポート)のサイズを取得する
    D3D11_VIEWPORT viewport{};
    UINT num_viewports{ 1 };
    immediate_context->RSGetViewports(&num_viewports, &viewport); // レンダリングパイプラインで使われるビューポートの配列を取得

    // スクリーン座標
    // left-top
    float x0{ position.x };
    float y0{ position.y };
    // right-top
    float x1{ position.x + size.x };
    float y1{ position.y };
    // left-bottom
    float x2{ position.x };
    float y2{ position.y + size.y };
    // right-bottom
    float x3{ position.x + size.x };
    float y3{ position.y + size.y };

    // NDC変換
    x0 = 2.0f * x0 / viewport.Width - 1.0f;
    y0 = 1.0f - 2.0f * y0 / viewport.Height;

    x1 = 2.0f * x1 / viewport.Width - 1.0f;
    y1 = 1.0f - 2.0f * y1 / viewport.Height;

    x2 = 2.0f * x2 / viewport.Width - 1.0f;
    y2 = 1.0f - 2.0f * y2 / viewport.Height;

    x3 = 2.0f * x3 / viewport.Width - 1.0f;
    y3 = 1.0f - 2.0f * y3 / viewport.Height;

    // 計算結果で頂点バッファオブジェクトを更新する
    HRESULT hr{ S_OK };
    D3D11_MAPPED_SUBRESOURCE mapped_subresource{}; // リソースのメモリマップを表現　メモリマップ(メモリ上の特定の範囲に直接アクセスできるようにする方法)
    hr = immediate_context->Map(vertex_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource); // GPU上のリソースに直接アクセスでき、CPUからのデータの読み書きができる(Unmapとペアで使う)
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    vertex* vertices{ reinterpret_cast<vertex*>(mapped_subresource.pData) }; // vertex型のデータを格納するためのポインタ変数

    // 頂点バッファに対する書き込み
    // 頂点バッファの各要素に値を設定することで、描画する図形の形状や色を指定することができる
    if (vertices != nullptr)
    {
        vertices[0].position = { x0, y0, 0 };
        vertices[1].position = { x1, y1, 0 };
        vertices[2].position = { x2, y2, 0 };
        vertices[3].position = { x3, y3, 0 };
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = color;
    }

    immediate_context->Unmap(vertex_buffer.Get(), 0); // 頂点バッファのマップ操作を終了するためのコマンド

    // 頂点バッファのバインド
    UINT stride{ sizeof(vertex) };
    UINT offset{ 0 };
    immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);

    // プリミティブタイプおよびデータの順序に関する情報のバインド(どんな形にするか)
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    // 入力レイアウトオブジェクトのバインド
    immediate_context->IASetInputLayout(input_layout.Get());

    // シェーダーのバインド
    immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
    immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);

    // プリミティブの描画
    immediate_context->Draw(4, 0);
}

// 文字描画処理
void sprite::textout(
    ID3D11DeviceContext* immediate_context, // デバイスコンテキスト
    std::string str,                        // 表示する文字列
    DirectX::XMFLOAT2 position,             // 左上の座標(スクリーン座標)
    DirectX::XMFLOAT2 size,                 // サイズ(スクリーン座標)
    DirectX::XMFLOAT4 color                 // 色
)
{
    float font_size_x = static_cast<float>(texture2d_desc.Width / 16);
    float font_size_y = static_cast<float>(texture2d_desc.Height / 16);
    float carriage = 0;
    for (const char c : str)
    {
        render(
            immediate_context,
            { position.x + carriage, position.y },
            size,
            color,
            0,
            { font_size_x * (c & 0x0F), font_size_y * (c >> 4) },
            { font_size_x, font_size_y });
        carriage += size.x;
    }
}