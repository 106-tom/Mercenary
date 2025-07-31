#include "math.h"

#include <stdlib.h>

float math::lerp(float a, float b, float t)
{
    return a * (1.0f - t) + (b * t);
}

float math::random_range(float min, float max)
{
    //0.0 ~ 1.0の間までのランダム値
    float value = static_cast<float>(rand()) / RAND_MAX;

    //min ~ max までのランダム値に変換
    return min + (max - min) * value;
}

// 2点間の距離計算
float math::calc_length(DirectX::XMVECTOR vec1, DirectX::XMVECTOR vec2)
{
    DirectX::XMVECTOR Vec = DirectX::XMVectorSubtract(vec1, vec2);
    return DirectX::XMVectorGetX(DirectX::XMVector3Length(Vec));
}
