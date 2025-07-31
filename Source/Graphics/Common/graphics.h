#pragma once

#include <d3d11.h>
#include <wrl.h>
#include <dxgi1_6.h>
#include <memory>
#include <mutex>

#include "Graphics/Debug/debug_renderer_shape.h"
#include "Graphics/Debug/debug_renderer_primitive.h"
#include "render_state.h"

// グラフィックス
class graphics
{
public:
    graphics() = default;
    ~graphics() = default;

    // インスタンス取得
    static graphics& instance()
    {
        static graphics instance;
        return instance;
    }

    // 初期化処理
    void initialize(HWND hwnd);

    // フルスクリーン化
    void fullscreen_window(bool fullscreen);

    // アダプター取得
    void get_high_performance_adapter(
        IDXGIFactory6* dxgi_factory6,
        IDXGIAdapter3** dxgi_adapter3);

    // スワップチェーン作成
    void create_swap_chain(IDXGIFactory6* dxgi_factory6);

    // クリア
    void clear(float r, float g, float b, float a);

    // レンダーターゲット設定!
    void set_render_targets();

    // 画面表示
    void present();

    // ウインドウハンドル取得
    HWND get_window_handle() { return hwnd; }

    // デバイス取得
    ID3D11Device* get_device() { return device.Get(); }

    // デバイスコンテキスト取得
    ID3D11DeviceContext* get_device_context() { return immediate_context.Get(); }

    // レンダーターゲットビュー取得
    ID3D11RenderTargetView* get_render_target_view() { return render_target_view.Get(); }

    // スワップチェーン取得
    IDXGISwapChain* get_swap_chain() { return swap_chain.Get(); }

    // 深度ステンシルビュー取得
    ID3D11DepthStencilView* get_depth_stencil_view() { return depth_stencil_view.Get(); }

    // スクリーン幅取得
    float get_screen_width() const { return screen_width; }

    // スクリーン高さ取得
    float get_screen_height() const { return screen_height; }

    // レンダーステート取得
    render_state* get_render_state() const { return render_states.get(); }

    // デバッグシェイプレンダラ取得
    debug_renderer_shape* get_debug_renderer_shape() const { return debug_renderer_shapes.get(); }

    // デバッグプリミティブレンダラ取得
    debug_renderer_primitive* get_debug_renderer_primitive() const { return debug_renderer_primitives.get(); }

    // ミューテックス取得
    std::mutex& get_mutex() { return mutex; }

private:
#if 1
    float screen_width  = 1920.0f;  // スクリーン幅
    float screen_height = 1080.0f;  // スクリーン高さ
#else
    float screen_width  = 1280.0f;  // スクリーン幅
    float screen_height = 720.0f;   // スクリーン高さ
#endif
    SIZE framebuffer_dimensions;

    BOOL fullscreen{ TRUE }; // フルスクリーンかどうか
    BOOL tearing_supported{ TRUE };
    BOOL vsync{ FALSE };
    RECT windowed_rect;

    std::mutex mutex; // ミューテックス

    HWND hwnd = nullptr; // ウィンドウハンドル

    Microsoft::WRL::ComPtr<ID3D11Device>           device;             // デバイス
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>    immediate_context;  // デバイスコンテキスト
    Microsoft::WRL::ComPtr<IDXGISwapChain1>        swap_chain;         // スワップチェーン
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> render_target_view; // レンダーターゲットビュー
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depth_stencil_view; // 深度ステンシルビュー
    Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter;

    D3D11_VIEWPORT viewport{}; // ビューポート

    std::unique_ptr<render_state> render_states; // レンダーステート

    std::unique_ptr<debug_renderer_shape>     debug_renderer_shapes;     // デバッグシェイプレンダラ
    std::unique_ptr<debug_renderer_primitive> debug_renderer_primitives; // デバッグプリミティブレンダラ
};