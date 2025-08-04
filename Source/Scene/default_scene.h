#pragma once

#include <DirectXMath.h>

#include "scene.h"

#include "Graphics/Common/render_state.h"
#include "Graphics/Model/gltf_model.h"
#include "Graphics/Shader/sky_map.h"
#include "Graphics/Sprite/sprite.h"

#include "System/Camera/camera.h"
#include "System/Camera/camera_controller.h"
#include "System/Common/misc.h"
#include "System/Common/high_resolution_timer.h"

// デフォルトシーン
class default_scene : public scene_base
{
public:
	default_scene() = default;
	~default_scene() override = default;

	///---------------------- 初期化処理関連 ----------------------///
	// 初期化処理
	void initialize() override;

	///---------------------- 更新処理関連 ----------------------///
	// 更新処理
	void update(float elapsed_time) override;

	// シーン用定数バッファ更新
	void update_scene_cb();

	// 影用定数バッファ更新
	void update_shadow_cb();

	///---------------------- 描画処理関連 ----------------------///
	// 描画処理
	void render(float elapsed_time) override;

	// 影描画処理
	void render_shadow(float elapsed_time);

	// imgui描画
	void draw_imgui() override;

	///---------------------- 終了化処理関連 ----------------------///
	// 終了化処理
	void finalize() override;

private:
	high_resolution_timer timer; // 色々使えるタイマー

	///---------------------- カメラ関係 ----------------------///
	std::unique_ptr<camera_controller> eye = nullptr; // カメラ
	DirectX::XMFLOAT3 target;                         // カメラの注視点
	DirectX::XMFLOAT3 eye_position;                   // カメラの位置
	
	///---------------------- グラフィックス関係変数 ----------------------///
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
	DirectX::XMFLOAT4 camera_position = { 0.0f,0.0f,-10.0f,1.0f };
	DirectX::XMFLOAT4 camera_focus{ 0.0f, 1.0f, 0.0f, 1.0f };

	DirectX::XMFLOAT4 light_direction = { 0.3f,-0.5f,1.0f, 0.0f };
	DirectX::XMFLOAT4 light_color = { 0.98f, 0.98f, 0.65f, 10.0f };
	bool enable_ssao = true;

	// シャドウマップ用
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

	// 定数バッファの種類
	enum class cb_type
	{
		scene,
		shadow,
		max
	};
	Microsoft::WRL::ComPtr<ID3D11Buffer> constant_buffers[static_cast<int>(cb_type::max)]; // 定数バッファ群

	enum class register_slot
	{
		scene = 2,
		shadow,
	};

	// ピクセルシェーダーの種類
	enum class ps_type
	{
		shadow,
		max
	};
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shaders[static_cast<int>(ps_type::max)]; // ピクセルシェーダー群

	// シェーダーリソースビューの種類
	enum class srv_type
	{
		ibl_diffuse,  // IBL拡散反射
		ibl_specular, // IBL鏡面反射
		lut,          // lut画像
		max
	};
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_views[static_cast<int>(srv_type::max)]; // シェーダーリソースビュー群

	///---------------------- スカイマップ ----------------------///
	std::unique_ptr<sky_map> sky;
	DirectX::XMMATRIX   skyViewProjection{};
	DirectX::XMFLOAT4X4 sky_view_projection{};

	///---------------------- モデル関係 ----------------------///
	enum class model_type
	{
		duck,
		plane,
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