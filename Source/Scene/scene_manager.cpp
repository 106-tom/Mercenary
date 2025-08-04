#include "scene_manager.h"

// 更新処理
void scene_manager::update(float elapsed_time)
{
    // 次シーンがあれば
    if (next_scene != nullptr)
    {
        clear();

        // 現在シーンを変更
        current_scene = next_scene;
        next_scene = nullptr;

        // シーン初期化処理
        if (!current_scene->is_ready())
        {
            current_scene->initialize();
        }
    }

    // 現在シーンがあれば
    if (current_scene != nullptr)
    {
        // 更新処理
        current_scene->update(elapsed_time);
    }
}

// 描画処理
void scene_manager::render(float elapsed_time)
{
    if (current_scene != nullptr)
    {
        current_scene->render(elapsed_time);
    }
}

// 終了化処理
void scene_manager::clear()
{
    if (current_scene != nullptr)
    {
        current_scene->finalize();
        delete current_scene;
        current_scene = nullptr;
    }
}

// 次シーン設定
void scene_manager::change_scene(scene_base* scene)
{
    next_scene = scene;
}
