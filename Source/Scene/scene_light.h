#pragma once

#include <DirectXMath.h>

#include "scene.h"

#include "Graphics/Common/render_state.h"
#include "Graphics/Model/gltf_model.h"
#include "Graphics/Shader/sky_map.h"

#include "System/Camera/camera.h"
#include "System/Camera/camera_controller.h"
#include "System/Common/misc.h"
#include "System/Common/high_resolution_timer.h"

// ライト実験用シーン
class scene_light : public base_scene
{
public:
	scene_light() = default;
	~scene_light() override = default;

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
	std::unique_ptr<camera_controller> eye = nullptr; // カメラの視点
	DirectX::XMFLOAT3 target;                         // カメラの注視点
	DirectX::XMFLOAT3 eye_position;                   // カメラの位置
	float             front_offset = 0.0f;            // エイム時カメラの前方へのオフセット値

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
		float cloud_time;

		DirectX::XMFLOAT2 scene_dummy;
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

	// ピクセルシェーダーの種類
	enum class ps_type
	{
		shadow,       // 影
		max
	};
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shaders[static_cast<int>(ps_type::max)]; // ピクセルシェーダー群

	// シェーダーリソースビューの種類
	enum class srv_type
	{
		ibl_diffuse,  // IBL拡散反射
		ibl_specular, // IBL鏡面反射
		lut,
		max
	};
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_views[static_cast<int>(srv_type::max)]; // シェーダーリソースビュー群

	///---------------------- スカイマップ ----------------------///
	std::unique_ptr<sky_map> sky;
	DirectX::XMMATRIX   skyViewProjection{};
	DirectX::XMFLOAT4X4 sky_view_projection{};

	///---------------------- モデル関係 ----------------------///
	// ステージ
	std::unique_ptr<model>            models[2];
	std::vector<model_resource::node> nodes[2];
	std::shared_ptr<model_resource>   mdl_resources[2];

	DirectX::XMFLOAT4X4 transform[2] // 姿勢
	{
		{
			1, 0, 0, 0,
			0, 1, 0, 0,
			0, 0, 1, 0,
			0, 0, 0, 1
		},
		{
			1, 0, 0, 0,
			0, 1, 0, 0,
			0, 0, 1, 0,
			0, 0, 0, 1
		}
	};
	DirectX::XMFLOAT3 scale[2]   { {5.0f, 5.0f, 5.0f},{0.01f, 0.01f, 0.01f} }; // 大きさ
	DirectX::XMFLOAT3 angle[2]   { {0.0f, 0.0f, 0.0f},{0.0f,  0.0f,  0.0f} };  // 回転
	DirectX::XMFLOAT3 position[2]{ {0.0f, 0.0f, 0.0f},{0.0f,  0.3f,  0.0f} };  // 位置
   	float scale_factor = 0.0f;

	// FPS計測
	int   frames = 0;
	float total_time = 0.0f;
	float elapsed = 0.0f;
	float average_time = 0.0f;
};