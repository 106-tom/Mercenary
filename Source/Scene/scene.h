#pragma once

#include <d3d11.h>
#include <windows.h>
#include <tchar.h>
#include <sstream>
#include <wrl.h>
#include <memory>

// シーンの基底クラス
class base_scene
{
public:
    base_scene() {}
    virtual ~base_scene() {}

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

private:
    bool ready = false; // シーン遷移準備完了かどうか
};