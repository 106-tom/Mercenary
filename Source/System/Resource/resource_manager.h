#pragma once

#include <memory>
#include <string>
#include <map>
#include <thread>
#include <mutex>
#include <condition_variable>

#include "Graphics/Model/gltf_model.h"

// リソースマネージャー
class resource_manager
{
private:
    resource_manager() = default;
    ~resource_manager() = default;

public:
    // 唯一のインスタンス取得
    static resource_manager& instance()
    {
        static resource_manager instance;
        return instance;
    }

    // 初期化
    void initialize();

    // 終了化
    void finalize();

    // ガベージコレクション
    void garbage_collect();

    // 読み込み中のリソースが読み込み完了するまで待つ
    void wait_on_pending();

    // モデルリソース読み込み非同期
    std::shared_ptr<model_resource> load_model_resource_async(const char* filename);

    // モデルリソース読み込み
    std::shared_ptr<model_resource> load_model_resource(const char* filename, bool instancing = false);

private:
    // ローディングスレッド
    void loading_thread(bool instancing = false);

    // スレッドを起こす
    void wake_up_loading_thread();

private:
    using model_map = std::map<std::string, std::weak_ptr<model_resource>>;

    model_map pendding_models;
    model_map loaded_models;

    std::unique_ptr<std::thread> thread;
    std::mutex					 mutex;
    HANDLE						 event = NULL;

    volatile bool				 exit_requested = false;
};