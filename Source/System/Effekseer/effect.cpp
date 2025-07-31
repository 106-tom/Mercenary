#include "effect.h"
#include "effect_manager.h"

#include "Graphics/Common/graphics.h"

effect::effect(const char* filename)
{
    std::lock_guard<std::mutex> lock(graphics::instance().get_mutex());

    // Effekseerのリソースを読み込む
    // EffekseerはUTF-16のファイルパス以外は対応していないため文字コード変換が必要
    char16_t utf16_filename[256];
    Effekseer::ConvertUtf8ToUtf16(utf16_filename, 256, filename);

    // Effekseer::Managerを取得
    Effekseer::ManagerRef effekseer_manager = effect_manager::instance().get_effekseer_manager();

    // Effekseerエフェクトを読み込む
    effekseer_effect = Effekseer::Effect::Create(effekseer_manager, (EFK_CHAR*)utf16_filename);
}

// エフェクト再生
Effekseer::Handle effect::play(const DirectX::XMFLOAT3& position, float scale)
{
    Effekseer::ManagerRef effekseer_manager = effect_manager::instance().get_effekseer_manager();

    Effekseer::Handle handle = effekseer_manager->Play(effekseer_effect, position.x, position.y, position.z);
    effekseer_manager->SetScale(handle, scale, scale, scale);
    return handle;
}

// エフェクト停止
void effect::stop(Effekseer::Handle handle)
{
    Effekseer::ManagerRef effekseer_manager = effect_manager::instance().get_effekseer_manager();

    effekseer_manager->StopEffect(handle);
}

// 座標設定
void effect::set_position(Effekseer::Handle handle, const DirectX::XMFLOAT3& position)
{
    Effekseer::ManagerRef effekseer_manager = effect_manager::instance().get_effekseer_manager();

    effekseer_manager->SetLocation(handle, position.x, position.y, position.z);
}

// スケール設定
void effect::set_scale(Effekseer::Handle handle, const DirectX::XMFLOAT3& scale)
{
    Effekseer::ManagerRef effekseer_manager = effect_manager::instance().get_effekseer_manager();

    effekseer_manager->SetScale(handle, scale.x, scale.y, scale.z);
}
