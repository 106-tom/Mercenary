#pragma once

#include <d3d11.h>
#include <windows.h>
#include <tchar.h>
#include <sstream>
#include <wrl.h>
#include <memory>

#include "Graphics/Shader/framebuffer.h"
#include "Graphics/Shader/fullscreen_quad.h"

// シーンの基底クラス
class scene_base
{
public:
    scene_base() {}
    virtual ~scene_base() {}

    // 初期化
    virtual void initialize() = 0;

    // 終了化
    virtual void finalize() = 0;

    // 更新処理
    virtual void update(float elapsed_time) = 0;

    // 描画処理
    virtual void render(float elapsed_time) = 0;

    // imgui描画
    virtual void draw_imgui() = 0;

    // シーン遷移準備完了しているか
    bool is_ready() const { return ready; }

    // シーン遷移準備完了設定
    void set_ready() { ready = true; }

    // オフスクリーンレンダリング
    void render_frame_buffer(
        ID3D11DeviceContext* dc,
        ID3D11ShaderResourceView** srv,
        uint32_t count,
        framebuffer* fb,
        fullscreen_quad* fq,
        ID3D11PixelShader* ps)
    {
        fb->clear(dc);
        fb->begin(dc);

        fq->render(dc, srv, 0, count, ps);
      
        fb->end(dc);
    }

private:
    bool ready = false; // シーン遷移準備完了かどうか
};