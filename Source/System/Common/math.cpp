#include "math.h"

#include <stdlib.h>

// 線形補完
float math::lerp(float a, float b, float t)
{
    return a * (1.0f - t) + (b * t);
}

// 指定範囲のランダム値を計算する
float math::random_range(float min, float max)
{
    //0.0 ~ 1.0の間までのランダム値
    float value = static_cast<float>(rand()) / RAND_MAX;

    //min ~ max までのランダム値に変換
    return min + (max - min) * value;
}

// 2点間の距離計算
float math::calc_two_point_distance(DirectX::XMVECTOR Point1, DirectX::XMVECTOR Point2)
{
    DirectX::XMVECTOR Distance = DirectX::XMVectorSubtract(Point1, Point2);
    return DirectX::XMVectorGetX(DirectX::XMVector3Length(Distance));
}
