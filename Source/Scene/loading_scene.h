#pragma once

#include <thread>

#include "scene_manager.h"
#include "scene.h"

#include "Graphics/Common/render_state.h"
#include "Graphics/Shader/framebuffer.h"
#include "Graphics/Shader/fullscreen_quad.h"
#include "Graphics/Sprite/sprite.h"

#include "System/Common/high_resolution_timer.h"
#include "System/Common/misc.h"

// ローディングシーン
class scene_loading : public scene_base
{
public:
	scene_loading(scene_base* next_scene) : next_scene(next_scene) {}
	scene_loading() = default;
	~scene_loading() override = default;

///---------------------- 初期化処理関連 ----------------------///

	// 初期化
	void initialize() override;

	// ローディングスレッド
	static void loading_thread(scene_loading* scene);

///---------------------- 更新処理関連 ----------------------///

	// 更新処理
	void update(float elapsed_time) override;

///---------------------- 描画処理関連 ----------------------///

	// 描画処理
	void render(float elapsed_time) override;

	// imgui描画
	void draw_imgui() override;

///---------------------- 終了化処理関連 ----------------------///

	// 終了化
	void finalize() override;

private:
///---------------------- スプライト関係 ----------------------///
	enum class ui_type
	{
		load_icon,
		load_text,
		idle,
		idle_text,
		atk,
		atk_text,
		info_text,
		max
	};
	const char* filename[static_cast<int>(ui_type::max)] = {
		"Asset/Sprite/load.png",
		"Asset/Sprite/Now.png",
		"Asset/Sprite/option/enemy_idle.png",
		"Asset/Sprite/option/shot_info.png",
		"Asset/Sprite/option/enemy_atk.png",
		"Asset/Sprite/option/counter_info.png",
		"Asset/Sprite/option/info.png",
	};
	
	std::unique_ptr<sprite> ui[static_cast<int>(ui_type::max)];

	float angle = 0.0f;
	float speed = 10.0f;

///---------------------- シーン関係 ----------------------///

	scene_base* next_scene = nullptr; // 切り替え先のシーン
	std::unique_ptr<std::thread> thread = nullptr;     // スレッド

///---------------------- グラフィックス関係 ----------------------///

	Microsoft::WRL::ComPtr<ID3D11Device>           device;             // デバイス
	Microsoft::WRL::ComPtr<ID3D11DeviceContext>    immediate_context;  // デバイスコンテキスト
	Microsoft::WRL::ComPtr<IDXGISwapChain>         swap_chain;         // スワップチェーン
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> render_target_view; // レンダーターゲットビュー
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depth_stencil_view; // 深度ステンシルビュー
	std::unique_ptr<render_state>                  render_states;      // レンダーステート
};