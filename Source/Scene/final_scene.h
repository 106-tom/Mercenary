#pragma once

#include <DirectXMath.h>
#include <future>

#include "scene_manager.h"
#include "scene.h"

#include "System/Camera/camera.h"
#include "System/Camera/camera_controller.h"

#include "Graphics/Common/render_state.h"

#include "Graphics/Model/gltf_model.h"

#include "Graphics/Shader/bloom.h"
#include "Graphics/Shader/cloudscapes.h"
#include "Graphics/Shader/framebuffer.h"
#include "Graphics/Shader/fullscreen_quad.h"
#include "Graphics/Shader/multiple_render_targets.h"
#include "Graphics/Shader/sky_map.h"

#include "Graphics/Sprite/sprite.h"

#include "System/Common/misc.h"
#include "System/Common/high_resolution_timer.h"

#include "Input/game_pad.h"

// 最終結果シーン
class final_scene : public scene_base
{
public:
	final_scene() = default;
	~final_scene() override = default;

	///---------------------- 初期化処理関連 ----------------------///

		// 初期化処理
	void initialize() override;

	///---------------------- 更新処理関連 ----------------------///

		// 更新処理
	void update(float elapsed_time) override;

	// シーン用定数バッファ更新
	void update_scene_constant_buffer();

	// 影用定数バッファ更新
	void update_shadow_constant_buffer();

	// カラーフィルター用定数バッファ更新
	void update_color_filter_constant_buffer();

	// 霧用定数バッファ更新
	void update_fog_constant_buffer();

	///---------------------- 描画処理関連 ----------------------///
		// 描画処理
	void render(float elapsed_time) override;

	// 影生成処理
	void render_shadow(float elapsed_time);
	// 影初期設定
	void initialize_shadowmap();

	// imgui描画
	void draw_imgui() override;


	///---------------------- 終了化処理関連 ----------------------///

		// 終了化処理
	void finalize() override;

private:
	high_resolution_timer timer;
	///---------------------- カメラ関係 ----------------------///

	std::unique_ptr<camera_controller> eye = nullptr; // カメラの視点
	DirectX::XMFLOAT3 target;                         // カメラの注視点
	DirectX::XMFLOAT3 eye_position;                   // カメラの位置
	float             front_offset = 0.0f;            // エイム時カメラの前方へのオフセット値

	///---------------------- スプライト関係 ----------------------///

	std::unique_ptr<sprite> title = nullptr;
	std::unique_ptr<sprite> text = nullptr;

	///---------------------- グラフィックス関係 ----------------------///

	Microsoft::WRL::ComPtr<ID3D11Device>           device;             // デバイス
	Microsoft::WRL::ComPtr<ID3D11DeviceContext>    immediate_context;  // デバイスコンテキスト
	Microsoft::WRL::ComPtr<IDXGISwapChain>         swap_chain;         // スワップチェーン
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> render_target_view; // レンダーターゲットビュー
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depth_stencil_view; // 深度ステンシルビュー
	std::unique_ptr<render_state>                  render_states;      // レンダーステート

	///---------------------- 定数バッファ ----------------------///

		// シーン用
	struct scene_constants
	{
		DirectX::XMFLOAT4X4 view;
		DirectX::XMFLOAT4X4 projection;
		DirectX::XMFLOAT4X4 view_projection;          // ビュー・プロジェクション変換行列

		DirectX::XMFLOAT4X4 inverse_projection;
		DirectX::XMFLOAT4X4 inverse_view_projection;

		DirectX::XMFLOAT4   camera_position; // カメラの位置

		DirectX::XMFLOAT4   light_direction; // ライトの向き
		DirectX::XMFLOAT4   light_color;     // ライトの色

		float time;

		DirectX::XMFLOAT3 scene_dummy;
	};
	scene_constants scene_constants;
	DirectX::XMFLOAT4 camera_position = { 0.0f,0.0f,-20.0f,1.0f };
	DirectX::XMFLOAT4 camera_focus{ 0.0f, 1.0f, 0.0f, 1.0f };

	DirectX::XMFLOAT4 light_direction = { 0.3f,-0.5f,1.0f, 0.0f };
	DirectX::XMFLOAT4 light_color = { 0.98f, 0.98f, 0.65f, 3.5f };
	bool enable_ssao = true;

	// カラーフィルター
	struct color_filter_constants
	{
		float hue_shift;  // 色相調整
		float saturation; // 彩度調整
		float brightness; // 明度調整
		float cf_dummy;      // パディング
	};
	color_filter_constants color_filter_constants;
	DirectX::XMFLOAT4 color_filter_parameter{ 0.0f, 1.5f, 1.0f, 0.0f };

	// シャドウマップ
	CONST LONG SHADOWMAP_WIDTH{ 1024 };
	CONST LONG SHADOWMAP_HEIGHT{ 1024 };

	static constexpr int shadow_buffer_size = 4; // シャドウマップの数

	struct shadowmap_constants
	{
		DirectX::XMFLOAT4X4 light_view_projection[shadow_buffer_size];	   // ライトの位置から見た射影行列
		DirectX::XMFLOAT4	shadow_bias{ 0.001f, 0.002f, 0.004f, 0.008f }; // 深度比較用のオフセット値
		float				shadow_attenuation{ 0.3f };					   // 影色
		DirectX::XMFLOAT3	shadow_dummy;
	};
	shadowmap_constants shadowmap_constants;

	Microsoft::WRL::ComPtr<ID3D11DepthStencilView>   shadowmap_depth_stencil_views[shadow_buffer_size];
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shadowmap_shader_resource_views[shadow_buffer_size];

	// フォグ
	struct fog_constants
	{
		DirectX::XMFLOAT4 fog_color = { 1.000f, 1.000f, 1.000f, 0.894f }; // w: fog intensuty
		float fog_density = 0.005f;
		float fog_height_falloff = 4.5f;
		float start_distance = 5.00f;
		float fog_cutoff_distance = 500.0f;
		float time_scale = 5.0f;
		float seed_scale = 5.0f;
		DirectX::XMFLOAT2 fog_dummy;
	};
	fog_constants fog_constants;

	// fxaa
	bool is_fast_approximate_anti_aliasing = true;

	// ブルーム
	std::unique_ptr<bloom> bloomer;

	// 定数バッファの種類
	enum class cb_type
	{
		scene,
		shadow,
		fog,
		color_filter,
		max
	};
	Microsoft::WRL::ComPtr<ID3D11Buffer> constant_buffers[static_cast<int>(cb_type::max)]; // 定数バッファ群
	enum class register_slot
	{
		scene = 2,
		shadow,
		fog,
		color_filter,
		vignette,
	};

	// ピクセルシェーダーの種類
	enum class ps_type
	{
		shadow,       // 影
		fxaa,         // FXAA
		ssao,         // SSAO
		fog,          // 霧
		heat_haze,    // 陽炎
		color_filter, // カラーフィルター
		bloom,        // ブルーム
		max
	};
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shaders[static_cast<int>(ps_type::max)]; // ピクセルシェーダー群

	// シェーダーリソースビューの種類
	enum class srv_type
	{
		ibl_diffuse,  // IBL拡散反射
		ibl_specular, // IBL鏡面反射
		max
	};
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_views[static_cast<int>(srv_type::max)]; // シェーダーリソースビュー群

	// フレームバッファの種類
	enum class fb_type
	{
		ssao,         // SSAO
		fxaa,         // FXAA
		fog,          // 霧
		heat_haze,    // 陽炎
		bloom,        // ブルーム
		max
	};
	std::unique_ptr<framebuffer> framebuffers[static_cast<int>(fb_type::max)]; // オフスクリーンバッファ
	std::unique_ptr<fullscreen_quad> offscreen;   // ポストエフェクト描画用
	std::unique_ptr<multiple_render_targets> multiple_render_target;

	///---------------------- スカイマップ ----------------------///

	std::unique_ptr<sky_map> sky;
	DirectX::XMMATRIX   skyViewProjection{};
	DirectX::XMFLOAT4X4 sky_view_projection{};

	///---------------------- 雲 ----------------------///
	std::unique_ptr<cloudscapes> cloudscapes;

	// スレッド
	std::vector<std::future<void>> tasks;

	///---------------------- モデル関係 ----------------------///
	// ステージ
	enum class model_type
	{
		stage,
		max
	};
	// モデルデータ
	struct model_data
	{
		std::unique_ptr<model>            model;
		std::vector<model_resource::node> node;
		std::shared_ptr<model_resource>   mdl_resource;

		DirectX::XMFLOAT4X4 transform;
		DirectX::XMFLOAT3   scale;
		DirectX::XMFLOAT3   angle;
		DirectX::XMFLOAT3   position;
		float               scale_factor;
	};
	std::vector<model_data> models;
};