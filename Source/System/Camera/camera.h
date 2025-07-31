#pragma once

#include <DirectXMath.h>

// カメラ
class camera
{
private:
    camera();
    ~camera() = default;

public:
    // インスタンス取得
    static camera& instance()
    {
        static camera instance;
        return instance;
    }

    // 指定方向を向く
    void set_look_at(const DirectX::XMFLOAT3& eye, const DirectX::XMFLOAT3& focus, const DirectX::XMFLOAT3& up);

    // パースペクティブ設定
    void set_perspective_fov(float fovY, float aspect, float nearZ, float farZ);

    // ビュー行列取得
    const DirectX::XMFLOAT4X4& get_view() const { return view; }

    //プロジェクション行列取得
    const DirectX::XMFLOAT4X4& get_projection() const { return projection; }

    // 視点取得
    const DirectX::XMFLOAT3& get_eye() const { return eye; }

    // 注視点取得
    const DirectX::XMFLOAT3& get_focus() const { return focus; }

    // 上方向取得
    const DirectX::XMFLOAT3& get_up() const { return up; }

    // 前方向取得
    const DirectX::XMFLOAT3& get_front() const { return front; }

    // 右方向取得
    const DirectX::XMFLOAT3& get_right() const { return right; }

private:
    DirectX::XMFLOAT4X4 view;       // ビュー行列
    DirectX::XMFLOAT4X4 projection; // プロジェクション行列

    DirectX::XMFLOAT3 eye;   // 視点
    DirectX::XMFLOAT3 focus; // 注視点

    DirectX::XMFLOAT3 up;    // 上方向
    DirectX::XMFLOAT3 front; // 前方向
    DirectX::XMFLOAT3 right; // 右方向
};