#pragma once

#include <windows.h>
#include <math.h>
#include <Xinput.h>
#include <vector>

using game_pad_button = unsigned int;

// ゲームパッド
class game_pad
{
public:
	static const game_pad_button BTN_UP             = (1 << 0);
	static const game_pad_button BTN_RIGHT          = (1 << 1);
	static const game_pad_button BTN_DOWN           = (1 << 2);
	static const game_pad_button BTN_LEFT           = (1 << 3);
	static const game_pad_button BTN_A	            = (1 << 4);
	static const game_pad_button BTN_B	            = (1 << 5);
	static const game_pad_button BTN_X	            = (1 << 6);
	static const game_pad_button BTN_Y	            = (1 << 7);
	static const game_pad_button BTN_START          = (1 << 8);
	static const game_pad_button BTN_BACK           = (1 << 9);
	static const game_pad_button BTN_LEFT_THUMB     = (1 << 10);
	static const game_pad_button BTN_RIGHT_THUMB    = (1 << 11);
	static const game_pad_button BTN_LEFT_SHOULDER  = (1 << 12);
	static const game_pad_button BTN_RIGHT_SHOULDER = (1 << 13);
	static const game_pad_button BTN_LEFT_TRIGGER   = (1 << 14);
	static const game_pad_button BTN_RIGHT_TRIGGER  = (1 << 15);

	static const game_pad_button BTN_LEFT_TRIGGER2  = (1 << 16);
	static const game_pad_button BTN_RIGHT_TRIGGER2 = (1 << 17);

public:
	game_pad() = default;
	~game_pad() = default;

	// 更新
	void update();

	// スロット設定
	void set_slot(int slot) { this->slot = slot; }

	// ボタン入力状態の取得
	game_pad_button get_button() const { return button_state[0]; }

	// ボタン押下状態の取得
	game_pad_button get_button_down() const { return button_down; }

	// ボタン押上状態の取得
	game_pad_button get_button_up() const { return button_up; }

	// 左スティックX軸入力状態の取得
	float get_axis_lx() const { return axis_lx; }

	// 左スティックY軸入力状態の取得
	float get_axis_ly() const { return axis_ly; }

	// 右スティックX軸入力状態の取得
	float get_axis_rx() const { return axis_rx; }

	// 右スティックY軸入力状態の取得
	float get_axis_ry() const { return axis_ry; }

	// 左トリガー入力状態の取得
	float get_trigger_left() const { return trigger_left; }

	// 右トリガー入力状態の取得
	float get_trigger_right() const { return trigger_right; }

	bool get_is_use_pad() { return is_use_pad; }
	bool get_is_use_mouse() { return is_use_mouse; }

private:
	game_pad_button button_state[2] = { 0 }; // ボタン入力状態
	game_pad_button button_down = 0;         // ボタン押上状態
	game_pad_button button_up = 0;           // ボタン押下状態

	float axis_lx = 0.0f; //左スティックX軸方向の入力値
	float axis_ly = 0.0f; //左スティックY軸方向の入力値
	float axis_rx = 0.0f; //右スティックX軸方向の入力値
	float axis_ry = 0.0f; //右スティックY軸方向の入力値

	float trigger_left = 0.0f;  //左トリガーの入力値
	float trigger_right = 0.0f; // 右トリガーの入力値

	int	slot = 0; // スロット

	bool is_use_pad = false;
	bool is_use_mouse = false;

	std::vector<int> valid_keys = {
		VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2, // マウスボタン
		VK_BACK, VK_TAB, VK_RETURN, VK_SHIFT, VK_CONTROL, VK_MENU, VK_PAUSE, VK_CAPITAL,
		VK_ESCAPE, VK_SPACE, VK_PRIOR, VK_NEXT, VK_END, VK_HOME, VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN,
		VK_SELECT, VK_PRINT, VK_EXECUTE, VK_SNAPSHOT, VK_INSERT, VK_DELETE, VK_HELP,
		'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', // 数字キー
		'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', // アルファベット
		VK_LWIN, VK_RWIN, VK_APPS, VK_NUMPAD0, VK_NUMPAD1, VK_NUMPAD2, VK_NUMPAD3, VK_NUMPAD4, VK_NUMPAD5, VK_NUMPAD6, VK_NUMPAD7, VK_NUMPAD8, VK_NUMPAD9, // テンキー
		VK_MULTIPLY, VK_ADD, VK_SEPARATOR, VK_SUBTRACT, VK_DECIMAL, VK_DIVIDE,
		VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12, // ファンクションキー
		VK_NUMLOCK, VK_SCROLL
	};
};