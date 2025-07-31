#pragma once
#include <d3d11.h>
#include <wrl.h>

// サンプラステート
enum class sampler_state
{
    point,              // ポイント
    linear,             // リニア
    anisotropic,        // アニソトロピック
    liner_border_black, // ボーダーブラック
    linear_clamp,       // クランプ
    comparision,        // 比較
    shadow,             // 影用
    mirror,

    max, // カウント用
};

// デプスステート
enum class depth_state
{
    test_and_write,   // 深度テスト、深度書き込み有り
    test_only,        // 深度テストのみ
    write_only,       // 深度書き込みのみ
    no_test_no_write, // 深度テスト、深度書き込み無し

    max, // カウント用
};

// ブレンドステート
enum class blend_state
{
    none,                    // 合成無し
    alpha,                   // 半透明
    add,                     // 加算合成
    subtract,                // 減算合成
    multiply,                // 乗算合成
    multiple_render_targets, // マルチプルレンダーターゲット

    max, // カウント用
};

// ラスタライザステート
enum class rasterizer_state
{
    solid,               // ベタ塗、カリング有り
    wireframe,           // ワイヤーフレーム、カリング有り
    solid_cull_none,     // ベタ塗、カリング無し
    wireframe_cull_none, // ワイヤーフレーム、カリング無し

    max, // カウント用
};

// レンダーステート
class render_state
{
public:
    render_state(ID3D11Device* device);
    ~render_state() = default;

    // サンプラステート取得
    ID3D11SamplerState* get_sampler_state(sampler_state state)
    {
        return sampler_states[static_cast<int>(state)].Get();
    }

    // デプスステート取得
    ID3D11DepthStencilState* get_depth_stencil_state(depth_state state) const
    {
        return depth_stencil_states[static_cast<int>(state)].Get();
    }

    // ブレンドステート取得
    ID3D11BlendState* get_blend_state(blend_state state) const
    {
        return blend_states[static_cast<int>(state)].Get();
    }

    // ラスタライザステート取得
    ID3D11RasterizerState* get_rasterizer_state(rasterizer_state state) const
    {
        return rasterizer_states[static_cast<int>(state)].Get();
    }

private:
    // サンプラステート群
    Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler_states[static_cast<int>(sampler_state::max)];

    // デプスステート群
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_stencil_states[static_cast<int>(depth_state::max)];

    // ブレンドステート群
    Microsoft::WRL::ComPtr<ID3D11BlendState> blend_states[static_cast<int>(blend_state::max)];

    // ラスタライザステート群
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizer_states[static_cast<int>(rasterizer_state::max)];
};
