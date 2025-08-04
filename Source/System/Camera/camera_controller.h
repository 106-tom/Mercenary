#pragma once

#include <algorithm>
#include <DirectXMath.h>

#include "camera.h"

// カメラコントローラー
class camera_controller
{
public:
    // カメラからコントローラーへパラメータを同期する
    void SyncCameraToController(const camera& camera);

    // コントローラーからカメラへパラメータを同期する
    void SyncControllerToCamera(camera& camera);

    camera_controller() = default;
    ~camera_controller() = default;
    
    // 更新処理
    void update(float elapsed_time);

    // 水平移動
    void pan(float delta_angle/*degrees*/)
    {
        angle.y += DirectX::XMConvertToRadians(delta_angle);
        if (angle.y < -DirectX::XM_PI)
        {
            angle.y += DirectX::XM_2PI;
        }
        if (angle.y > DirectX::XM_PI)
        {
            angle.y -= DirectX::XM_2PI;
        }
    }

    // 垂直移動
    void tilt(float delta_angle/*degrees*/, const float max_elevation_angle = 60.0f)
    {
        angle.x += DirectX::XMConvertToRadians(delta_angle);
        angle.x = std::min<float>(
            +DirectX::XMConvertToRadians(max_elevation_angle),
            std::max<float>(-DirectX::XMConvertToRadians(max_elevation_angle),
                angle.x));
    }

    // 位置取得
    DirectX::XMFLOAT3 position()
    {
        DirectX::XMFLOAT3 position;
        position.x = target.x + range * cosf(elevation) * sinf(azimuth);
        position.y = target.y + range * sinf(elevation);
        position.z = target.z + range * cosf(elevation) * cosf(azimuth);
        
        return position;
    }

    // 注視点設定
    void set_target(const DirectX::XMFLOAT3& target) { this->target = target; }
    // 注視点取得
    const DirectX::XMFLOAT3& get_target() const { return target; };
    // 視点取得
    DirectX::XMFLOAT3& get_eye() { return eye; }
    // 角度取得
    void set_angle(const float& angle) { this->angle.y = angle; }

private:
    // X,Y軸
    float axis_x = 0.0f;
    float axis_y = 0.0f;

    DirectX::XMFLOAT3 target{ 0, 0, 0 }; // 注視点
    DirectX::XMFLOAT3 angle{ 0, 0, 0 };  // 回転角度

    DirectX::XMFLOAT3 right{};    // 右方向
   
    float roll_speed = DirectX::XMConvertToRadians(90.0f); // 回転速度
  
    float range = 1.2f; // 注視点から視点までの距離
   
    float max_angle_x = DirectX::XMConvertToRadians(60);  // 回転角度の最大値
    float min_angle_x = DirectX::XMConvertToRadians(-60); // 回転角度の最低値

    float azimuth = 0.0f;   // 方位角
    float elevation = 0.0f; // 仰角

    DirectX::XMFLOAT3 eye   = { 0.0f, 0.0f, 0.0f };
    DirectX::XMFLOAT3 focus = { 0.0f, 0.0f, 0.0f };
    DirectX::XMFLOAT3 up    = { 0.0f, 0.0f, 0.0f };

    float distance_eye_to_target = 0.0f; // 視点から注視点までの距離
    // X,Y回転角
    float angleX   = 0.0f;
    float angleY   = 0.0f;
};