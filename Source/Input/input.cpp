#include "input.h"

input* input::inst = nullptr;

// コンストラクタ
input::input(HWND hWnd)
	: mouse(hWnd)
{
	inst = this;
}

// 更新処理
void input::update()
{
	game_pad.update();
	mouse.update();
}
