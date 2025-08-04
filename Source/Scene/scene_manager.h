#pragma once
#include "scene.h"

class scene_manager
{
private:
    scene_manager() = default;
    ~scene_manager() = default;

public:
    // 唯一のインスタンス取得
    static scene_manager& instance()
    {
        static scene_manager instance;
        return instance;
    }

    // 更新処理
    void update(float elapsed_time);

    // 描画処理
    void render(float elapsed_time);

    // 終了化処理
    void clear();

    // 次シーン設定
    void change_scene(scene_base* scene);

    scene_base* current_scene = nullptr; // 現在シーン
    scene_base* next_scene = nullptr;    // 次シーン
};