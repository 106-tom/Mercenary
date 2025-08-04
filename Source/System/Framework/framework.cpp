#include "framework.h"

#include "Scene/final_scene.h"
#include "Scene/default_scene.h"

#include "Graphics/Common/graphics.h"
#include "Graphics/Common/gpu_resource.h"

#include "System/Effekseer/effect_manager.h"
#include "System/Common/imgui_renderer.h"


framework::framework(HWND hwnd) : hwnd(hwnd), input(hwnd)
{
}

// 初期化処理
bool framework::initialize()
{
	// グラフィックス初期化処理
	graphics::instance().initialize(hwnd);

	// imgui初期化処理
	imgui_renderer::initialize(hwnd, graphics::instance().get_device(), graphics::instance().get_device_context());

	// シーン初期化処理
#if 0
	scene_manager::instance().change_scene(new final_scene);
#else
	scene_manager::instance().change_scene(new default_scene);
#endif

	// エフェクトマネージャー初期化処理
	effect_manager::instance().initialize();

	return true;
}

// 更新処理
void framework::update(float elapsed_time/*Elapsed seconds from last frame*/)
{
	// imguiフレーム開始処理
	imgui_renderer::new_frame();

	// インプット更新処理
	input.update();

	// シーン更新処理
	scene_manager::instance().update(elapsed_time);
}

// 描画処理
void framework::render(float elapsed_time/*Elapsed seconds from last frame*/)
{
	std::lock_guard<std::mutex> lock(graphics::instance().get_mutex());

	// シーン描画処理
	scene_manager::instance().render(elapsed_time);

	// imgui描画処理
	imgui_renderer::render(graphics::instance().get_device_context());

	// 画面表示処理
	graphics::instance().present();
}

// 終了化処理
bool framework::finalize()
{
	// imgui終了化処理
	imgui_renderer::finalize();

	// シーン終了化処理
	scene_manager::instance().clear();

	// エフェクトマネージャー終了化処理
	effect_manager::instance().finalize();

	return true;
}

// フレームレート計算処理
void framework::calculate_frame_stats()
{
	if (++frames, (timer.time_stamp() - elapsed_time) >= 1.0f)
	{
		float fps = static_cast<float>(frames);
		std::wostringstream outs;
		outs.precision(6);
		outs << APPLICATION_NAME << L" : FPS : " << fps << L" / " << L"Frame Time : " << 1000.0f / fps << L" (ms)";
		SetWindowTextW(hwnd, outs.str().c_str());

		frames = 0;
		elapsed_time += 1.0f;
	}
}

// アプリケーションループ
int framework::run()
{
	MSG msg{};

	if (!initialize())
	{
		return 0;
	}

	while (WM_QUIT != msg.message)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		else
		{
			timer.tick();
			calculate_frame_stats();
			update(timer.time_interval());
			render(timer.time_interval());
		}
	}

	return finalize() ? static_cast<int>(msg.wParam) : 0;
}

// メッセージハンドラ
LRESULT framework::handle_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
#ifdef USE_IMGUI
	if (imgui_renderer::handle_message(hwnd, msg, wparam, lparam))
		return true;
#endif
	switch (msg)
	{
	case WM_PAINT:
	{
		PAINTSTRUCT ps{};
		BeginPaint(hwnd, &ps);

		EndPaint(hwnd, &ps);
	}
	break;

	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	case WM_CREATE:
		break;
	case WM_KEYDOWN:
		if (wparam == VK_ESCAPE)
		{
			PostMessage(hwnd, WM_CLOSE, 0, 0);
		}
		break;
	case WM_ENTERSIZEMOVE:
		timer.stop();
		break;
	case WM_EXITSIZEMOVE:
		timer.start();
		break;
	default:
		return DefWindowProc(hwnd, msg, wparam, lparam);
	}
	return 0;
}
