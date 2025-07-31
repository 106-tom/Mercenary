#pragma once
#include "System/Common/misc.h"
#include "System/Common/high_resolution_timer.h"

#include "Input/input.h"

#include "Scene/scene_manager.h"

#ifdef USE_IMGUI
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
extern ImWchar glyphRangesJapanese[];
#endif

CONST LPCWSTR APPLICATION_NAME{ L"Mercenary" };

// フレームワーク
class framework
{
public:
	framework(HWND hwnd);
	~framework() = default;

	// アプリケーションループ
	int run();

	// メッセージハンドラ
	LRESULT CALLBACK handle_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

private:
	// 初期化処理
	bool initialize();

	// 更新処理
	void update(float elapsed_time);

	// 描画処理
	void render(float elapsed_time);

	// 終了化処理
	bool finalize();

	// フレームレート計算
	void calculate_frame_stats();

private:
	int					  sync_interval = 0;    // FPS上限を決める変数
	const HWND			  hwnd;                 // ウィンドウハンドル
	high_resolution_timer timer;                // タイマー
	input				  input;                // コントローラーインプット
	uint32_t			  frames{ 0 };          // フレーム
	float				  elapsed_time{ 0.0f }; // 経過時間
};