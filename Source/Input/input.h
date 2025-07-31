#pragma once

#include "game_pad.h"
#include "mouse.h"

// インプット
class input
{
public:
	input(HWND hwnd);
	~input() = default;

	// インスタンス取得
	static input& instance() { return *inst; }

	// 更新処理
	void update();

	// ゲームパッド取得
	game_pad& get_game_pad() { return game_pad; }

	// マウス取得
	mouse& get_mouse(){ return mouse; }

private:
	static input* inst; // インスタンス
	game_pad game_pad;  // ゲームパッド
	mouse mouse;        // マウス
};
