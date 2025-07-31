#pragma once

#include <Windows.h>

using mouse_button = unsigned int;

// マウス
class mouse
{
public:
	static const mouse_button BTN_LEFT   = (1 << 0);
	static const mouse_button BTN_MIDDLE = (1 << 1);
	static const mouse_button BTN_RIGHT  = (1 << 2);

public:
	mouse(HWND hWnd);
	~mouse() = default;

	// 更新
	void update();

	// ボタン入力状態の取得
	const mouse_button get_button() const { return button_state[0]; }

	// ボタン押下状態の取得
	const mouse_button get_button_down() const { return button_down; }

	// ボタン押上状態の取得
	const mouse_button get_button_up() const { return button_up; }

	// ホイール値の設定
	const void set_wheel(int wheel) { this->wheel[0] += wheel; }

	// ホイール値の取得
	const int get_wheel() const { return wheel[1]; }

	// マウスカーソルX座標取得
	int get_position_x() const { return position_x[0]; }

	// マウスカーソルY座標取得
	const int get_position_y() const { return position_y[0]; }

	// 前回のマウスカーソルX座標取得
	const int get_old_position_x() const { return position_x[1]; }

	// 前回のマウスカーソルY座標取得
	const int get_old_position_y() const { return position_y[1]; }

	// スクリーン幅設定
	void set_screen_width(int width) { screen_width = width; }

	// スクリーン高さ設定
	void set_screen_height(int height) { screen_height = height; }

	// スクリーン幅取得
	const int get_screen_width() const { return screen_width; }

	// スクリーン高さ取得
	const int get_screen_height() const { return screen_height; }

private:
	mouse_button button_state[2] = { 0 }; // ボタン入力状態
	mouse_button button_down = 0;         // ボタン押上状態
	mouse_button button_up = 0;           // ボタン押下状態

	int position_x[2];     // マウスカーソルX座標
	int position_y[2];     // マウスカーソルY座標
	int wheel[2];          // ホイール値

	int screen_width = 0;  // スクリーン幅
	int screen_height = 0; // スクリーン高さ

	HWND hwnd = nullptr;
};
