#include "default_scene.h"
#include "loading_scene.h"
#include "scene_manager.h"

#include "imgui/imgui.h"

#include "Graphics/Common/graphics.h"
#include "Graphics/Common/gpu_resource.h"

#include "Input/input.h"

#include "System/Resource/resource_manager.h"

// 初期化処理
void default_scene::initialize()
{
	// リソース取得
	{
		device = graphics::instance().get_device();
		immediate_context = graphics::instance().get_device_context();
		swap_chain = graphics::instance().get_swap_chain();
		render_target_view = graphics::instance().get_render_target_view();
		depth_stencil_view = graphics::instance().get_depth_stencil_view();
		render_states = std::make_unique<render_state>(device.Get());
	}

	// サンプラーステート設定
	ID3D11SamplerState* samplers[] = {
		render_states->get_sampler_state(sampler_state::point),
		render_states->get_sampler_state(sampler_state::linear),
		render_states->get_sampler_state(sampler_state::anisotropic),
		render_states->get_sampler_state(sampler_state::liner_border_black),
		render_states->get_sampler_state(sampler_state::linear_clamp),
		render_states->get_sampler_state(sampler_state::comparision),
		render_states->get_sampler_state(sampler_state::shadow),
	};
	immediate_context->PSSetSamplers(0, _countof(samplers), samplers);

	// 定数バッファ作成
	{
		// シーン用
		gpu_resource::create_constant_buffer(
			device.Get(),
			sizeof(scene_constants),
			constant_buffers[static_cast<int>(cb_type::scene)].GetAddressOf()
		);
		// 影用
		gpu_resource::create_constant_buffer(
			device.Get(),
			sizeof(shadowmap_constants),
			constant_buffers[static_cast<int>(cb_type::shadow)].GetAddressOf(),
			true
		);
	}

	// IBLテクスチャ読み込み
	{
		// 拡散反射テクスチャ読み込み
		gpu_resource::load_texture(
			device.Get(),
			"Asset/Sky/diffuse_iem.dds",
			shader_resource_views[static_cast<int>(srv_type::ibl_diffuse)].GetAddressOf());

		// 鏡面反射テクスチャ読み込み
		gpu_resource::load_texture(
			device.Get(),
			"Asset/Sky/specular_pmrem.dds",
			shader_resource_views[static_cast<int>(srv_type::ibl_specular)].GetAddressOf());

		// lutテクスチャ読み込み
		gpu_resource::load_texture(
			device.Get(),
			"Asset/Sky/lut_ggx.dds",
			shader_resource_views[static_cast<int>(srv_type::lut)].GetAddressOf());
	}

	// スカイマップ作成
	sky = std::make_unique<sky_map>(
		device.Get(),
		"Asset/Sky/sky.hdr");

	// 影作成
	{
		D3D11_TEXTURE2D_DESC texture2d_desc{};
		texture2d_desc.Width = SHADOWMAP_WIDTH;
		texture2d_desc.Height = SHADOWMAP_HEIGHT;
		texture2d_desc.MipLevels = 1;
		texture2d_desc.ArraySize = 1;
		texture2d_desc.Format = DXGI_FORMAT_R32_TYPELESS;
		texture2d_desc.SampleDesc.Count = 1;
		texture2d_desc.SampleDesc.Quality = 0;
		texture2d_desc.Usage = D3D11_USAGE_DEFAULT;
		texture2d_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
		texture2d_desc.CPUAccessFlags = 0;
		texture2d_desc.MiscFlags = 0;

		for (int index = 0; index < shadow_buffer_size; ++index)
		{
			HRESULT hr;
			Microsoft::WRL::ComPtr<ID3D11Texture2D> depth_buffer{};
			hr = device->CreateTexture2D(&texture2d_desc, NULL, depth_buffer.GetAddressOf());
			_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

			//	深度ステンシルビュー生成
			D3D11_DEPTH_STENCIL_VIEW_DESC depth_stencil_view_desc{};
			depth_stencil_view_desc.Format = DXGI_FORMAT_D32_FLOAT;
			depth_stencil_view_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
			depth_stencil_view_desc.Texture2D.MipSlice = 0;
			hr = device->CreateDepthStencilView(depth_buffer.Get(),
				&depth_stencil_view_desc,
				shadowmap_depth_stencil_views[index].GetAddressOf());
			_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

			//	シェーダーリソースビュー生成
			D3D11_SHADER_RESOURCE_VIEW_DESC shader_resource_view_desc{};
			shader_resource_view_desc.Format = DXGI_FORMAT_R32_FLOAT;
			shader_resource_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			shader_resource_view_desc.Texture2D.MostDetailedMip = 0;
			shader_resource_view_desc.Texture2D.MipLevels = 1;
			hr = device->CreateShaderResourceView(depth_buffer.Get(),
				&shader_resource_view_desc,
				shadowmap_shader_resource_views[index].GetAddressOf());
			_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
		}
	}

	// モデル作成
	{
		models.resize(2);

		models[0].mdl_resource = resource_manager::instance().load_model_resource("Asset/Model/Duck.glb");
		models[0].model = std::make_unique<model>(models[0].mdl_resource);
		models[0].node = models[0].mdl_resource->get_nodes();
		models[0].scale    = { 1.0f, 1.0f, 1.0f };
		models[0].angle    = { 0.0f, 0.0f, 0.0f };
		models[0].position = { 0.0f, 0.3f, 0.0f };

		models[1].mdl_resource = resource_manager::instance().load_model_resource("Asset/Model/TwoSidedPlane.glb");
		models[1].model = std::make_unique<model>(models[1].mdl_resource);
		models[1].node = models[1].mdl_resource->get_nodes();
		models[1].scale    = { 5.0f, 5.0f, 5.0f };
		models[1].angle    = { 0.0f, 0.0f, 0.0f };
		models[1].position = { 0.0f, 0.0f, 0.0f };
	}

	// カメラ作成
	{
		eye = std::make_unique<camera_controller>();
		camera& camera = camera::instance();
		eye->SyncCameraToController(camera);
	}
}

void default_scene::update(float elapsed_time)
{
	update_scene_cb();

	update_shadow_cb();

	// モデル姿勢更新
	{
		for (auto& model : models)
		{
			DirectX::XMMATRIX S{ DirectX::XMMatrixScaling(model.scale.x, model.scale.y, model.scale.z) };
			DirectX::XMMATRIX R{ DirectX::XMMatrixRotationRollPitchYaw(model.angle.x, model.angle.y, model.angle.z) };
			DirectX::XMMATRIX T{ DirectX::XMMatrixTranslation(model.position.x, model.position.y, model.position.z) };

			DirectX::XMStoreFloat4x4(&model.transform, S * R * T);
		}
	}

	eye->update(elapsed_time);
}

void default_scene::update_scene_cb()
{
	// シーン用定数バッファ更新
	camera& camera = camera::instance();

	DirectX::XMMATRIX View = DirectX::XMLoadFloat4x4(&camera.get_view());
	DirectX::XMMATRIX Projection = DirectX::XMLoadFloat4x4(&camera.get_projection());
	DirectX::XMMATRIX viewProjection = View * Projection;

	DirectX::XMStoreFloat4x4(&scene_constants.view_projection, viewProjection);
	DirectX::XMStoreFloat4x4(&scene_constants.view, View);
	DirectX::XMStoreFloat4x4(&scene_constants.projection, Projection);

	DirectX::XMStoreFloat4x4(&scene_constants.inverse_projection, DirectX::XMMatrixInverse(NULL, Projection));
	DirectX::XMStoreFloat4x4(&scene_constants.inverse_view_projection, DirectX::XMMatrixInverse(NULL, viewProjection));

	scene_constants.light_direction = light_direction;
	scene_constants.light_color     = light_color;
	scene_constants.camera_position = camera_position;

	timer.tick();
	scene_constants.time = timer.time_stamp();
	
	immediate_context->UpdateSubresource(constant_buffers[static_cast<int>(cb_type::scene)].Get(), 0, 0, &scene_constants, 0, 0);
	immediate_context->VSSetConstantBuffers(static_cast<int>(register_slot::scene), 1, constant_buffers[static_cast<int>(cb_type::scene)].GetAddressOf());
	immediate_context->PSSetConstantBuffers(static_cast<int>(register_slot::scene), 1, constant_buffers[static_cast<int>(cb_type::scene)].GetAddressOf());
}

void default_scene::update_shadow_cb()
{
	D3D11_MAPPED_SUBRESOURCE mapped_resource;
	immediate_context->Map(constant_buffers[static_cast<int>(cb_type::shadow)].Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_resource);
	memcpy(mapped_resource.pData, &shadowmap_constants, sizeof(shadowmap_constants));
	immediate_context->Unmap(constant_buffers[static_cast<int>(cb_type::shadow)].Get(), 0);

	immediate_context->VSSetConstantBuffers(static_cast<int>(register_slot::shadow), 1, constant_buffers[static_cast<int>(cb_type::shadow)].GetAddressOf());
	immediate_context->PSSetConstantBuffers(static_cast<int>(register_slot::shadow), 1, constant_buffers[static_cast<int>(cb_type::shadow)].GetAddressOf());

	//	シャドウマップ更新
	for (int index = 0; index < shadow_buffer_size; ++index)
	{
		immediate_context->PSSetShaderResources(10 + index, 1, shadowmap_shader_resource_views[index].GetAddressOf());
	}
}

// 描画処理
void default_scene::render(float elapsed_time)
{
	// レンダーターゲット設定
	{
		FLOAT color[]{ 0.0f, 0.0f, 0.0f, 1.0f };
		immediate_context->ClearRenderTargetView(render_target_view.Get(), color);
		immediate_context->OMSetRenderTargets(1, render_target_view.GetAddressOf(), depth_stencil_view.Get());
		immediate_context->ClearDepthStencilView(depth_stencil_view.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
		immediate_context->OMSetRenderTargets(1, render_target_view.GetAddressOf(), depth_stencil_view.Get());
	}

	// レンダーステート設定
	{
		immediate_context->OMSetBlendState(render_states->get_blend_state(blend_state::none), nullptr, 0xFFFFFFFF);
		immediate_context->OMSetDepthStencilState(render_states->get_depth_stencil_state(depth_state::no_test_no_write), 0);
		immediate_context->RSSetState(render_states->get_rasterizer_state(rasterizer_state::solid));
	}
	
	D3D11_VIEWPORT viewport;
	UINT num_viewports{ 1 };
	immediate_context->RSGetViewports(&num_viewports, &viewport);

	camera& camera = camera::instance();
	DirectX::XMFLOAT4X4 view = camera.get_view();
	DirectX::XMFLOAT4X4 projection = camera.get_projection();

	// スカイマップ描画
	skyViewProjection = DirectX::XMLoadFloat4x4(&view) * DirectX::XMLoadFloat4x4(&projection);
	DirectX::XMStoreFloat4x4(&sky_view_projection, skyViewProjection);
	sky->render(immediate_context.Get(), sky_view_projection);

	// モデル描画
	{
		immediate_context->OMSetDepthStencilState(render_states->get_depth_stencil_state(depth_state::test_and_write), 0);
		for (auto& model : models)
		{
			model.model->render(immediate_context.Get(), model.transform, model.node, false);
		}
	}

	render_shadow(elapsed_time);

	immediate_context->RSSetViewports(1, &viewport);

	draw_imgui();
}

// 影生成
void default_scene::render_shadow(float elapsed_time)
{
	float aspect_ratio, fov_y{ DirectX::XMConvertToRadians(45.0f) };
	{
		D3D11_VIEWPORT viewport;
		UINT num_viewports{ 1 };
		immediate_context->RSGetViewports(&num_viewports, &viewport);
		aspect_ratio = viewport.Width / viewport.Height;
	}

	camera& camera = camera::instance();
	DirectX::XMVECTOR cameraUp{ DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f) }, cameraRight, cameraFront, cameraPosition;
	{
		cameraPosition = DirectX::XMLoadFloat3(&camera.get_eye());
		DirectX::XMMATRIX vm = DirectX::XMMatrixLookAtLH(cameraPosition,
			DirectX::XMLoadFloat3(&camera.get_focus()), cameraUp);
		vm = DirectX::XMMatrixInverse(nullptr, vm);
		cameraRight = DirectX::XMVector3Normalize(vm.r[0]);
		cameraUp = DirectX::XMVector3Normalize(vm.r[1]);
		cameraFront = DirectX::XMVector3Normalize(vm.r[2]);
	}

	// ライトの位置から見た視線行列を生成
	DirectX::XMVECTOR LightPosition = DirectX::XMLoadFloat4(&light_direction);
	LightPosition = DirectX::XMVectorScale(LightPosition, -50.0f);
	DirectX::XMMATRIX V = DirectX::XMMatrixLookAtLH(LightPosition,
		DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));

	// シャドウマップに描画したい範囲の射影行列を生成
	DirectX::XMMATRIX P = DirectX::XMMatrixOrthographicLH(200.0f, 200.0f, 0.1f, 200.0f);
	// ライトビュープロジェクション行列を保存
	DirectX::XMMATRIX LVP;
	LVP = V * P;

	//	シャドウマップの分割エリア定義
	const float	SplitAreaTable[] =
	{
		0.1f,
		5.0f,
		20.0f,
		50.0f,
		100.0f,
	};

	// ビューポートの設定
	D3D11_VIEWPORT viewport{};
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.Width = static_cast<float>(SHADOWMAP_WIDTH);
	viewport.Height = static_cast<float>(SHADOWMAP_HEIGHT);
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	immediate_context->RSSetViewports(1, &viewport);

	for (int index = 0; index < shadow_buffer_size; ++index)
	{
		// シャドウマップ用の深度バッファに設定
		immediate_context->ClearDepthStencilView(shadowmap_depth_stencil_views[index].Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
		immediate_context->OMSetRenderTargets(0, nullptr, shadowmap_depth_stencil_views[index].Get());

		float	near_depth = SplitAreaTable[index + 0];
		float	far_depth = SplitAreaTable[index + 1];

		//	エリアを内包する視推台の8頂点を算出する
		DirectX::XMVECTOR	vertex[8];
		{
			//	エリアの近平面の中心からの上面までの距離を求める
			float	nearY = tanf(fov_y * 0.5f) * near_depth;

			//	エリアの近平面の中心からの右面までの距離を求める
			float	nearX = nearY * aspect_ratio;

			//	エリアの遠平面の中心からの上面までの距離を求める
			float	farY = tanf(fov_y * 0.5f) * far_depth;

			//	エリアの遠平面の中心からの右面までの距離を求める
			float	farX = farY * aspect_ratio;

			//	エリアの近平面の中心座標を求める
			DirectX::XMVECTOR	NearPosition = DirectX::XMVectorAdd(cameraPosition,
				DirectX::XMVectorScale(cameraFront, near_depth));

			//	エリアの遠平面の中心座標を求める
			DirectX::XMVECTOR	FarPosition = DirectX::XMVectorAdd(cameraPosition,
				DirectX::XMVectorScale(cameraFront, far_depth));

			//	8頂点を求める
			{
				// 近平面の右上
				vertex[0] = DirectX::XMVectorAdd(NearPosition,
					DirectX::XMVectorAdd(
						DirectX::XMVectorScale(cameraUp, nearY),
						DirectX::XMVectorScale(cameraRight, nearX)));
				// 近平面の左上
				vertex[1] = DirectX::XMVectorAdd(NearPosition,
					DirectX::XMVectorAdd(
						DirectX::XMVectorScale(cameraUp, nearY),
						DirectX::XMVectorScale(cameraRight, -nearX)));
				// 近平面の右下
				vertex[2] = DirectX::XMVectorAdd(NearPosition,
					DirectX::XMVectorAdd(
						DirectX::XMVectorScale(cameraUp, -nearY),
						DirectX::XMVectorScale(cameraRight, nearX)));
				// 近平面の左下
				vertex[3] = DirectX::XMVectorAdd(NearPosition,
					DirectX::XMVectorAdd(
						DirectX::XMVectorScale(cameraUp, -nearY),
						DirectX::XMVectorScale(cameraRight, -nearX)));

				// 遠平面の右上
				vertex[4] = DirectX::XMVectorAdd(FarPosition,
					DirectX::XMVectorAdd(DirectX::XMVectorScale(cameraUp, farY),
						DirectX::XMVectorScale(cameraRight, farX)));
				// 遠平面の左上
				vertex[5] = DirectX::XMVectorAdd(FarPosition,
					DirectX::XMVectorAdd(DirectX::XMVectorScale(cameraUp, farY),
						DirectX::XMVectorScale(cameraRight, -farX)));
				// 遠平面の右下
				vertex[6] = DirectX::XMVectorAdd(FarPosition,
					DirectX::XMVectorAdd(DirectX::XMVectorScale(cameraUp, -farY),
						DirectX::XMVectorScale(cameraRight, farX)));
				// 遠平面の左下
				vertex[7] = DirectX::XMVectorAdd(FarPosition,
					DirectX::XMVectorAdd(DirectX::XMVectorScale(cameraUp, -farY),
						DirectX::XMVectorScale(cameraRight, -farX)));
			}
		}

		//	8頂点をライトビュープロジェクション空間に変換して、最大値、最小値を求める
		DirectX::XMFLOAT3	vertexMin(FLT_MAX, FLT_MAX, FLT_MAX), vertexMax(-FLT_MAX, -FLT_MAX, -FLT_MAX);
		for (auto& it : vertex)
		{
			DirectX::XMFLOAT3	p;
			DirectX::XMStoreFloat3(&p, DirectX::XMVector3TransformCoord(it, LVP));

			vertexMin.x = min(p.x, vertexMin.x);
			vertexMin.y = min(p.y, vertexMin.y);
			vertexMax.x = max(p.x, vertexMax.x);
			vertexMax.y = max(p.y, vertexMax.y);
		}

		//	クロップ行列を求める
		DirectX::XMMATRIX	ClopMatrix = DirectX::XMMatrixIdentity();
		{
			float	xScale = 2.0f / (vertexMax.x - vertexMin.x);
			float	yScale = 2.0f / (vertexMax.y - vertexMin.y);
			float	xOffset = -0.5f * (vertexMax.x + vertexMin.x) * xScale;
			float	yOffset = -0.5f * (vertexMax.y + vertexMin.y) * yScale;
			DirectX::XMFLOAT4X4	clopMatrix;
			DirectX::XMStoreFloat4x4(&clopMatrix, ClopMatrix);
			clopMatrix._11 = xScale;
			clopMatrix._22 = yScale;
			clopMatrix._41 = xOffset;
			clopMatrix._42 = yOffset;
			ClopMatrix = DirectX::XMLoadFloat4x4(&clopMatrix);
		}

		//	ライトビュープロジェクション行列にクロップ行列を乗算
		DirectX::XMFLOAT4X4 light_view_projection;
		DirectX::XMStoreFloat4x4(&light_view_projection, LVP * ClopMatrix);
		shadowmap_constants.light_view_projection[index] = light_view_projection;

		// 定数バッファの更新
		{
			// 0番はメッシュ側で更新している
			scene_constants.view_projection = light_view_projection;

			immediate_context->UpdateSubresource(constant_buffers[static_cast<int>(cb_type::scene)].Get(), 0, 0, &scene_constants, 0, 0);
			immediate_context->VSSetConstantBuffers(1, 1, constant_buffers[static_cast<int>(cb_type::scene)].GetAddressOf());
			immediate_context->PSSetConstantBuffers(1, 1, constant_buffers[static_cast<int>(cb_type::scene)].GetAddressOf());
		}
		immediate_context->OMSetBlendState(render_states->get_blend_state(blend_state::alpha), nullptr, 0xFFFFFFFF);	
		immediate_context->OMSetDepthStencilState(render_states->get_depth_stencil_state(depth_state::test_and_write), 0);

		//	モデル描画
		models[1].model->render(immediate_context.Get(), models[1].transform, models[1].node, true);
	}

	immediate_context->OMSetRenderTargets(1, render_target_view.GetAddressOf(), depth_stencil_view.Get());
}


void default_scene::draw_imgui()
{
	// シェーダーGUI
	DirectX::XMFLOAT2 pos = { 1420.0f, 0.0f };
	ImGui::SetNextWindowPos(ImVec2(pos.x, pos.y), ImGuiCond_Once);
	ImGui::SetNextWindowSize(ImVec2(500.0f, 1080.0f), ImGuiCond_Once);
	ImGui::StyleColorsClassic();
	if (ImGui::Begin(u8"Shader"))
	{
		// FPS
		ImGui::SetNextTreeNodeOpen(true, ImGuiSetCond_Once);
		ImGui::Text("FPS : %.2f", timer.calc_fps());

		ImGui::SetNextTreeNodeOpen(true, ImGuiSetCond_Once);
		// Directional Light
		if (ImGui::TreeNode("Directional Light"))
		{
			ImGui::SliderFloat3("Light Direction", &light_direction.x, -1.0f, +1.0f);
			ImGui::SliderFloat("Light Intensity", &light_color.w, 0.0f, +100.0f);
			ImGui::ColorEdit3("Light Color", &light_color.x);

			ImGui::TreePop();
		}

		if (ImGui::TreeNode("Models"))
		{
			for (std::size_t i = 0; i < models.size(); ++i)
			{
				if (ImGui::TreeNode((std::string("model_") + std::to_string(i)).data()))
				{
					auto& model = models[i];
					ImGui::SliderFloat3((std::string("Scale") + std::to_string(i)).data(), &models[i].scale.x, -10.0f, +10.0f);
					ImGui::SliderFloat3((std::string("Rotation") + std::to_string(i)).data(), &models[i].angle.x, -10.0f, +10.0f);
					ImGui::SliderFloat3((std::string("Translation") + std::to_string(i)).data(), &models[i].position.x, -10.0f, +10.0f);
					ImGui::TreePop();
				}
			}
			ImGui::TreePop();
		}
	}
	ImGui::End();
}

void default_scene::finalize()
{
	// リソースマネージャーの初期化処理
	resource_manager::instance().finalize();
}