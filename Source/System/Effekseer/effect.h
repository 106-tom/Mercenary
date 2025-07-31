#pragma once

#include <DirectXMath.h>
#include <Effekseer.h>

// エフェクト
class effect
{
public:
    effect(const char* filename);
    ~effect() = default;

    // エフェクト再生
    Effekseer::Handle play(const DirectX::XMFLOAT3& position, float scale = 0.1f);

    // エフェクト停止
    void stop(Effekseer::Handle handle);

    // 座標設定
    void set_position(Effekseer::Handle handle, const DirectX::XMFLOAT3& position);

    // スケール設定
    void set_scale(Effekseer::Handle handle, const DirectX::XMFLOAT3& scale);

private:
    Effekseer::EffectRef effekseer_effect;
    Effekseer::Handle    handle;
};