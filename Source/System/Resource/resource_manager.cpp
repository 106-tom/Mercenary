#include "resource_manager.h"

#include "Graphics/Common/graphics.h"

// 初期化処理
void resource_manager::initialize()
{
	// イベント作成
	event = CreateEvent(NULL, false, false, NULL);

	// スレッド開始
	thread = std::make_unique<std::thread>([this] { loading_thread(); });
}

// 終了化処理
void resource_manager::finalize()
{
	// スレッド終了要求
	//exit_requested = true;

	//// スレッドが終了するまで待つ
	//if (thread != nullptr)
	//{
	//	wake_up_loading_thread();
	//	thread->join();
	//}

	//// イベント終了
	//if (event != NULL)
	//{
	//	CloseHandle(event);
	//	event = NULL;
	//}

	//// 管理しているリソースクリア
	//pendding_models.clear();
	loaded_models.clear();
}

// ガベージコレクション
void resource_manager::garbage_collect()
{
	wait_on_pending();

	std::lock_guard<std::mutex> lock(mutex);

	// モデル
	{
		bool foundOne = true;
		while (foundOne)
		{
			foundOne = false;
			auto it = loaded_models.begin();
			while (it != loaded_models.end())
			{
				if (it->second.expired())
				{
					foundOne = true;

					auto temp = it;
					++it;
					loaded_models.erase(temp);
				}
				else
				{
					++it;
				}
			}
		}
	}
}

// 読み込み中のリソースが読み込み完了するまで待つ 
void resource_manager::wait_on_pending()
{
	size_t numPending = 0;
	do
	{
		{
			std::lock_guard<std::mutex> lock(mutex);
			numPending = pendding_models.size();
		}

		if (numPending)
		{
			Sleep(16);
		}
	} while (numPending);
}

// モデルリソース読み込み
std::shared_ptr<model_resource> resource_manager::load_model_resource_async(const char* filename)
{
	std::lock_guard<std::mutex> lock(mutex);

	std::shared_ptr<model_resource> resource;

	// 読み込み済みリソースがあるかチェック
	{
		model_map::iterator it = loaded_models.find(filename);
		if (it != loaded_models.end())
		{
			// リンク（寿命）が切れていないか確認
			if (!it->second.expired())
			{
				resource = it->second.lock();
			}
		}
	}

	// 読み込み中リソースがあるかチェック
	if (resource == nullptr)
	{
		model_map::iterator it = pendding_models.find(filename);
		if (it != pendding_models.end())
		{
			resource = it->second.lock();
		}
	}

	// 新規リソースを作成し、読み込み中リストに追加
	if (resource == nullptr)
	{
		resource = std::make_shared<model_resource>();
		pendding_models[filename] = resource;
		// スレッドを起こす
		wake_up_loading_thread();
	}

	return resource;
}

std::shared_ptr<model_resource> resource_manager::load_model_resource(const char* filename, bool instancing)
{
	// モデルを検索
	model_map::iterator it = loaded_models.find(filename);
	
	// モデルが見つかった場合そのモデルをリターン
	if (it != loaded_models.end()) {
		// リンク（寿命）が切れていないか確認
		if (!it->second.expired())
		{
			// 読み込み済みのモデルリソースを返す
			return it->second.lock();
		}
	}

	// 新規モデルリソース作成＆読み込み
	ID3D11Device* device = graphics::instance().get_device();
	auto model = std::make_shared<model_resource>();
	model->load(device, filename, instancing);

	// マップに登録
	loaded_models[filename] = model;

	return model;
}

// ローディングスレッド
void resource_manager::wake_up_loading_thread()
{
	if (event != NULL)
	{
		SetEvent(event);
	}
}


// スレッドを起こす
void resource_manager::loading_thread(bool instancing)
{
	while (!exit_requested)
	{
		// スレッドが起きるまで待つ
		WaitForSingleObject(event, INFINITE);
		
		if (exit_requested)
		{
			break;
		}

		// 読み込み処理
		ID3D11Device* device = graphics::instance().get_device();
		std::string filename;
		bool pending = true;
		while (pending)
		{
			// モデルリソース
			{
				std::shared_ptr<model_resource> model;
				// マップから読み込み情報取得
				{
					std::lock_guard<std::mutex> lock(mutex);

					// 先頭の読み込み情報を取得
					model_map::iterator it = pendding_models.begin();

					// 読み込むものがなければ終了
					if (it == pendding_models.end())
					{
						pending = false;
						continue;
					}

					// これから読み込むファイル名情報取得
					filename = it->first;

					// これから読み込むリソースを取得
					model = it->second.lock();
				}
				// 読み込み
				model->load(device, filename.c_str(), instancing);

				// 読み込み済みリソースの登録と読み込み中リソースの解除
				{
					std::lock_guard<std::mutex> lock(mutex);
					loaded_models[filename] = model;
					pendding_models.erase(filename);
				}
			}
		}
	}
}