#pragma once
#include <DirectXMath.h>

// 計算関数
class math
{
public:
    // 線形補完
    static float lerp(float a, float b, float t);

    // 指定範囲のランダム値を計算する
    static float random_range(float min, float max);

    // 2点間の距離算出
    static float calc_length(DirectX::XMVECTOR vec1, DirectX::XMVECTOR vec2);
};