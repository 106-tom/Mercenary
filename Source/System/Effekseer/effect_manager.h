#pragma once

#include<DirectXMath.h>
#include<Effekseer.h>
#include<EffekseerRendererDx11.h>

// エフェクトマネージャー
class effect_manager
{
private:
    effect_manager() = default;
    ~effect_manager() = default;

public:
    // 唯一のインスタンス取得
    static effect_manager& instance()
    {
        static effect_manager instance;
        return instance;
    }

    // 初期化処理
    void initialize();

    // 終了化処理
    void finalize();

    // 更新処理
    void update(float elapsed_time);

    // 描画処理
    void render(const DirectX::XMFLOAT4X4& view, const DirectX::XMFLOAT4X4& projection);
    
    // Effekseerマネージャーの取得
    Effekseer::ManagerRef get_effekseer_manager() { return effekseer_manager; }

private:
    Effekseer::ManagerRef          effekseer_manager;
    EffekseerRenderer::RendererRef effekseer_renderer;
};
