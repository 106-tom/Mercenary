#pragma once

#include <Windows.h>
#include <d3d11.h>

// ImGui描画
class imgui_renderer
{
public:
	// 初期化処理
	static void initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* dc);

	// 終了化処理
	static void finalize();

	// フレーム開始処理
	static void new_frame();

	// 描画処理
	static void render(ID3D11DeviceContext* context);

	// win32メッセージハンドラ
	static LRESULT handle_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
};