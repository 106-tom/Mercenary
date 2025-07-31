#include "scene_loading.h"
#include "imgui/imgui.h"

#include "Input/input.h"

#include "Graphics/Common/graphics.h"
#include "Graphics/Common/gpu_resource.h"

// 初期化処理
void scene_loading::initialize()
{
    device = graphics::instance().get_device();
    immediate_context = graphics::instance().get_device_context();
    swap_chain = graphics::instance().get_swap_chain();
    render_target_view = graphics::instance().get_render_target_view();
    depth_stencil_view = graphics::instance().get_depth_stencil_view();
    render_states = std::make_unique<render_state>(device.Get());

    // ローディングアイコン作成
    for (int i = 0; i < static_cast<int>(ui_type::max); ++i)
    {
        ui[i] = std::make_unique<sprite>(device.Get(), filename[i]);
    }
   
    // スレッド開始
    thread = std::make_unique<std::thread>(loading_thread, this);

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
   
}

// 終了化処理
void scene_loading::finalize()
{
    if (thread != nullptr)
    {
        thread->join();
        thread = nullptr;
    }
    
}

// 更新処理
void scene_loading::update(float elapsed_time)
{
    constexpr float speed = 180;
    angle += speed * elapsed_time;
    // 次のシーンの準備が完了したら
    if (next_scene->is_ready())
    {
            // シーンを切り替える
            scene_manager::instance().change_scene(next_scene);
            
            next_scene = nullptr;
    }
}

// 描画処理
void scene_loading::render(float elapsed_time)
{
    // レンダーターゲット設定
    FLOAT color[]{ 0.0f, 0.0f, 0.0f, 1.0f };
    immediate_context->ClearRenderTargetView(render_target_view.Get(), color);
    immediate_context->OMSetRenderTargets(1, render_target_view.GetAddressOf(), depth_stencil_view.Get());

    // レンダーステート設定
    {
        immediate_context->OMSetBlendState(render_states->get_blend_state(blend_state::alpha), nullptr, 0xFFFFFFFF);
        
        immediate_context->OMSetDepthStencilState(render_states->get_depth_stencil_state(depth_state::no_test_no_write), 0);
        
        immediate_context->RSSetState(render_states->get_rasterizer_state(rasterizer_state::solid_cull_none));
    }
    
    // NowLoading描画
    {
        ui[static_cast<int>(ui_type::load_text)]->render(
            immediate_context.Get(),
            { 280.0f, 740.0f },
            { 1050.0f, 150.0f }
        );

        ui[static_cast<int>(ui_type::load_icon)]->render(
            immediate_context.Get(),
            { 1300.0f, 700.0f },
            { 300.0f, 300.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            angle
        );
    }

    // 射撃説明
    {
        ui[static_cast<int>(ui_type::idle)]->render(
            immediate_context.Get(),
            { 400.0f, 100.0f },
            { 300.0f, 300.0f }
        );

        ui[static_cast<int>(ui_type::idle_text)]->render(
            immediate_context.Get(),
            { 300.0f, 400.0f },
            { 500.0f, 100.0f }
        );
    }

    // カウンター説明
    {
        ui[static_cast<int>(ui_type::atk)]->render(
            immediate_context.Get(),
            { 1200.0f, 100.0f },
            { 300.0f, 300.0f }
        );
    
        ui[static_cast<int>(ui_type::atk_text)]->render(
            immediate_context.Get(),
            { 1100.0f, 400.0f },
            { 500.0f, 100.0f }
        );
    }

    // 操作説明
    {
        ui[static_cast<int>(ui_type::info_text)]->render(
            immediate_context.Get(),
            { 730.0f, 540.0f },
            { 500.0f, 150.0f }
        );
    }

    //draw_imgui();
}

// ImGui描画
void scene_loading::draw_imgui()
{
    DirectX::XMFLOAT2 pos = { 1020.0f, 0.0f };
    ImGui::SetNextWindowPos(ImVec2(pos.x, pos.y), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(200.0f, 1080.0f), ImGuiCond_Once);
    ImGui::StyleColorsClassic();

    if (ImGui::Begin(u8"Scene Game"))
    {
        ImGui::SetNextTreeNodeOpen(true, ImGuiSetCond_Once);
        if (ImGui::TreeNode("angle"))
        {
            ImGui::SliderFloat("angle", &angle, 0.0f, 10000.0f);
            ImGui::TreePop();
        }
    }
    ImGui::End();
}

// ローディングスレッド
void scene_loading::loading_thread(scene_loading* scene)
{
    // COM関連の初期化でスレッド毎に呼ぶ必要がある
    CoInitialize(nullptr);

    // 次のシーンの初期化を行う
    scene->next_scene->initialize();

    // スレッドが終わる前にCOM関連の終了化
    CoUninitialize();

    // 次のシーンの準備完了設定
    scene->next_scene->set_ready();
}