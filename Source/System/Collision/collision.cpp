#include "collision.h"


// 円柱と円柱の交差判定
bool collision::intersect_cylinder_vs_cylinder(
    const DirectX::XMFLOAT3& position_a, 
    float radius_a, 
    float height_a,
    const DirectX::XMFLOAT3& position_b,
    float radius_b, 
    float height_b, 
    DirectX::XMFLOAT3& out_position_b)
{
    // ＸＺ平面での範囲チェック
    float vx = position_b.x - position_a.x;
    float vz = position_b.z - position_a.z;
    float length = sqrtf(vx * vx + vz * vz);
    float range = radius_a + radius_b;
    if (length > range)
    {
        return false;
    }

    // AがBを押し出す
    vx /= length;
    vz /= length;
    out_position_b.x = position_a.x + vx * range;
    out_position_b.y = position_b.y;
    out_position_b.z = position_a.z + vz * range;

    return true;
}

bool collision::intersect_sphere_vs_cylinder(
    const DirectX::XMFLOAT3& sphere_position, 
    float sphere_radius, 
    const DirectX::XMFLOAT3& cylinder_position, 
    float cylinder_radius, 
    float cylinder_height, 
    DirectX::XMFLOAT3& out_cylinder_position)
{
    if (sphere_position.y > cylinder_position.y + cylinder_height)
    {
        return false;
    }
    float vx = cylinder_position.x - sphere_position.x;
    float vz = cylinder_position.z - sphere_position.z;
    float length = sqrtf(vx * vx + vz * vz);
    float range = sphere_radius + cylinder_radius;
    if (length > range)
    {
        return false;
    }

    // AがBを押し出す
    vx /= length;
    vz /= length;
    out_cylinder_position.x = sphere_position.x + vx * range;
    out_cylinder_position.y = cylinder_position.y;
    out_cylinder_position.z = sphere_position.z + vz * range;

    return true;
}

// レイと球の交差判定
bool collision::intersect_ray_vs_sphere(
    DirectX::XMVECTOR ray_origin,
    DirectX::XMVECTOR ray_direction, 
    DirectX::XMVECTOR sphere_center,
    float sphere_radius, 
    float& t_min)
{
    DirectX::XMVECTOR m = DirectX::XMVectorSubtract(ray_origin, sphere_center);

    // 現在の距離
    float current_distance = DirectX::XMVectorGetX(DirectX::XMVector3Length(m));

    //// レイの始点が球体の内側にいるかどうかをチェック
    if (current_distance < sphere_radius) {
        // レイの始点がすでに球体の内側にいる場合、即座に衝突として処理
        t_min = 0.0f;
        return true;  // 衝突
    }

    // a, b, c は二次方程式の係数
    float a = DirectX::XMVectorGetX(DirectX::XMVector3Dot(ray_direction, ray_direction)); // 常に1（正規化されているため）
    float b = 2.0f * DirectX::XMVectorGetX(DirectX::XMVector3Dot(m, ray_direction));
    float c = DirectX::XMVectorGetX(DirectX::XMVector3Dot(m, m)) - sphere_radius * sphere_radius;

    // 判別式を計算
    float discriminant = b * b - 4.0f * a * c;

    // 判別式が負の場合、交差はない
    if (discriminant < 0.0f)
        return false;

    // tの最小値を計算（交差がある場合）
    t_min = (-b - sqrtf(discriminant)) / (2.0f * a);

    // t_min が正の場合は交差点がレイ上に存在
    return t_min >= 0.0f;
}

// レイと円柱の交差判定
bool collision::intersect_ray_vs_cylinder(
    const DirectX::XMVECTOR& ray_origin, 
    const DirectX::XMVECTOR& ray_direction,
    const DirectX::XMVECTOR& cylinder_base_center, 
    const DirectX::XMVECTOR& cylinder_axis,
    float cylinder_radius, 
    float cylinder_height, 
    float& t_min)
{
    // 円柱の軸を正規化
    DirectX::XMVECTOR axis_norm = DirectX::XMVector3Normalize(cylinder_axis);

    // レイの原点から円柱の基底中心までのベクトル
    DirectX::XMVECTOR d = DirectX::XMVectorSubtract(ray_origin, cylinder_base_center);

    // レイと円柱軸の垂直・平行成分に分解
    DirectX::XMVECTOR ray_dir_perp = DirectX::XMVectorSubtract(ray_direction, DirectX::XMVectorMultiply(DirectX::XMVector3Dot(ray_direction, axis_norm), axis_norm));
    DirectX::XMVECTOR d_perp = DirectX::XMVectorSubtract(d, DirectX::XMVectorMultiply(DirectX::XMVector3Dot(d, axis_norm), axis_norm));

    // 垂直方向の平方距離とレイの方向
    float a = DirectX::XMVector3Dot(ray_dir_perp, ray_dir_perp).m128_f32[0];
    float b = 2.0f * DirectX::XMVector3Dot(ray_dir_perp, d_perp).m128_f32[0];
    float c = DirectX::XMVector3Dot(d_perp, d_perp).m128_f32[0] - cylinder_radius * cylinder_radius;

    // 判別式で交差をチェック
    float discriminant = b * b - 4.0f * a * c;
    if (discriminant < 0) return false;

    // 交点を計算
    float sqrt_disc = sqrtf(discriminant);
    float t1 = (-b - sqrt_disc) / (2.0f * a);
    float t2 = (-b + sqrt_disc) / (2.0f * a);

    // 円柱の高さ範囲に収まる交点があるか確認
    DirectX::XMVECTOR point1 = DirectX::XMVectorAdd(ray_origin, DirectX::XMVectorScale(ray_direction, t1));
    DirectX::XMVECTOR point2 = DirectX::XMVectorAdd(ray_origin, DirectX::XMVectorScale(ray_direction, t2));
    float height1 = DirectX::XMVector3Dot(DirectX::XMVectorSubtract(point1, cylinder_base_center), axis_norm).m128_f32[0];
    float height2 = DirectX::XMVector3Dot(DirectX::XMVectorSubtract(point2, cylinder_base_center), axis_norm).m128_f32[0];

    // 高さ範囲内の交点を確認
    bool intersects = false;
    if (t1 > 0 && height1 >= 0 && height1 <= cylinder_height) {
        t_min = t1;
        intersects = true;
    }
    if (t2 > 0 && height2 >= 0 && height2 <= cylinder_height && (!intersects || t2 < t_min)) {
        t_min = t2;
        intersects = true;
    }

    // 円柱の端面と交差するか確認
    if (!intersects) {
        float t_base = DirectX::XMVector3Dot(DirectX::XMVectorSubtract(cylinder_base_center, ray_origin), axis_norm).m128_f32[0] /
            DirectX::XMVector3Dot(ray_direction, axis_norm).m128_f32[0];
        float t_top = DirectX::XMVector3Dot(DirectX::XMVectorSubtract(DirectX::XMVectorAdd(cylinder_base_center, DirectX::XMVectorScale(cylinder_axis, cylinder_height)), ray_origin), axis_norm).m128_f32[0] /
            DirectX::XMVector3Dot(ray_direction, axis_norm).m128_f32[0];

        DirectX::XMVECTOR base_point = DirectX::XMVectorAdd(ray_origin, DirectX::XMVectorScale(ray_direction, t_base));
        DirectX::XMVECTOR top_point =  DirectX::XMVectorAdd(ray_origin, DirectX::XMVectorScale(ray_direction, t_top));

        if (t_base > 0 && DirectX::XMVector3LengthSq(DirectX::XMVectorSubtract(base_point, cylinder_base_center)).m128_f32[0] <= cylinder_radius * cylinder_radius) {
            t_min = t_base;
            intersects = true;
        }
        if (t_top > 0 && DirectX::XMVector3LengthSq(DirectX::XMVectorSubtract(top_point, (DirectX::XMVectorAdd(cylinder_base_center, DirectX::XMVectorScale(cylinder_axis, cylinder_height))))).m128_f32[0] <= cylinder_radius * cylinder_radius &&
            (!intersects || t_top < t_min)) {
            t_min = t_top;
            intersects = true;
        }
    }

    return intersects;
}

// レイとモデルの交差判定
using namespace DirectX;
int collision::intersect_ray_vs_triangles(
    const float* positions, 
    const uint32_t offset, 
    const uint32_t stride, 
    const uint32_t* indices, 
    const size_t index_count,
    const DirectX::XMFLOAT4& ray_position, 
    const DirectX::XMFLOAT4& ray_direction, 
    DirectX::XMFLOAT4& intersection_point, 
    DirectX::XMFLOAT3& intersection_normal, 
    float& distance, 
    const bool RHS)
{
    const bool CCW{ RHS }; // Counterclockwise 3D triangle ABC
    const int C0{ 0 };
    const int C1{ CCW ? 1 : 2 };
    const int C2{ CCW ? 2 : 1 };

    // Ray-triangle intersection 
    // In this handout, we explore the steps needed to compute the intersection of a ray with a triangle, and then to
    // compute the barycentric coordinates of that intersection.First, we consider the geometry of such an intersection :
    //
    // where a ray with origin P and direction D intersects a triangle defined by its vertices, A, B, and C at intersection
    // point Q.The square region diagrammatically surrounding triangle ABC represents the supporting plane of the
    // triangle, i.e., the plane that the triangle lies on.
    //
    // To perform ray - triangle intersection, we must perform two steps :
    //
    //  1. Determine the point of intersection, Q.
    //  2. Determine if Q lies inside of triangle ABC.
    //
    int intersection_count{ 0 };
    int intersected_triangle_index{ -1 };

    const float ray_length_limit{ distance };
    float closest_distance{ FLT_MAX };

    XMVECTOR XP{}, XN{}; // closest cross point
    const XMVECTOR P{ XMVectorSet(ray_position.x, ray_position.y, ray_position.z, 1) };
    const XMVECTOR D{ XMVector3Normalize(XMVectorSet(ray_direction.x, ray_direction.y, ray_direction.z, 0)) };

    using byte = uint8_t;
    const byte* p{ reinterpret_cast<const byte*>(positions) + offset };
    const size_t triangle_count{ index_count / 3 };
    for (size_t triangle_index = 0; triangle_index < triangle_count; triangle_index++)
    {
        const XMVECTOR A{ XMVectorSet(
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C0] * stride))[0],
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C0] * stride))[1],
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C0] * stride))[2],
            1.0f
        ) };
        const XMVECTOR B{ XMVectorSet(
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C1] * stride))[0],
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C1] * stride))[1],
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C1] * stride))[2],
            1.0f
        ) };
        const XMVECTOR C{ XMVectorSet(
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C2] * stride))[0],
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C2] * stride))[1],
            (reinterpret_cast<const float*>(p + indices[triangle_index * 3 + C2] * stride))[2],
            1.0f
        ) };

        // Determining Q
        // Determining the point of intersection Q in turn requires us to take two more steps :
        //  1. Determine the equation of the supporting plane for triangle ABC.
        //  2. Intersect the ray with the supporting plane.
        // We・ｽfll handle these steps in reverse order.
        XMVECTOR Q{};

        // 1. Determine the equation of the supporting plane for triangle ABC.
        const XMVECTOR N{ XMVector3Normalize(XMVector3Cross(XMVectorSubtract(B, A), XMVectorSubtract(C, A))) };
        const float d{ XMVectorGetByIndex(XMVector3Dot(N, A), 0) };

        // 2. Intersect the ray with the supporting plane.
        const float denominator{ XMVectorGetByIndex(XMVector3Dot(N, D), 0) };
        if (denominator < 0) // Note that if N.D = 0 , then D is parallel to the plane and the ray does not intersect the plane.
        {
            const float numerator{ d - XMVectorGetByIndex(XMVector3Dot(N, P), 0) };
            const float t{ numerator / denominator };

            if (t > 0 && t < ray_length_limit) // Forward and Length limit of Ray
            {
                Q = XMVectorAdd(P, XMVectorScale(D, t));

                // Triangle inside - outside testing

                // CHRISTER ERICSON. "REAL-TIME COLLISION DETECTION" pp.204
                // Test if point Q lies inside the counterclockwise 3D triangle ABC

                // Translate point and triangle so that point lies at origin

                const XMVECTOR QA{ XMVectorSubtract(A, Q) };
                const XMVECTOR QB{ XMVectorSubtract(B, Q) };
                const XMVECTOR QC{ XMVectorSubtract(C, Q) };

                XMVECTOR U{ XMVector3Cross(QB, QC) };
                XMVECTOR V{ XMVector3Cross(QC, QA) };
                if (XMVectorGetByIndex(XMVector3Dot(U, V), 0) < 0)
                {
                    continue;
                }

                XMVECTOR W{ XMVector3Cross(QA, QB) };
                if (XMVectorGetByIndex(XMVector3Dot(U, W), 0) < 0)
                {
                    continue;
                }
                if (XMVectorGetByIndex(XMVector3Dot(V, W), 0) < 0)
                {
                    continue;
                }

                // Otherwise Q must be in (or on) the triangle
                if (t < closest_distance)
                {
                    closest_distance = t;
                    intersected_triangle_index = static_cast<int>(triangle_index);
                    XP = Q;
                    XN = N;
                }
                intersection_count++;
            }
        }
    }
    if (intersection_count > 0)
    {
        XMStoreFloat4(&intersection_point, XP);
        XMStoreFloat3(&intersection_normal, XN);
        distance = closest_distance;
    }
    return intersected_triangle_index;
}

// スクリーンからワールド座標へ変換
DirectX::XMFLOAT4 collision::convert_screen_to_world(
    LONG x, 
    LONG y, 
    float z, 
    D3D11_VIEWPORT vp, 
    const DirectX::XMFLOAT4X4& view_projection)
{
    XMFLOAT4 p;
    XMStoreFloat4(&p,
        XMVector3TransformCoord(
            XMVector3TransformCoord(
                XMVectorSet(static_cast<float>(x), static_cast<float>(y), z, 1),
                XMMatrixInverse(NULL,
                    XMMatrixSet(
                        vp.Width * 0.5f, 0.0f, 0.0f, 0.0f,
                        0.0f, -vp.Height * 0.5f, 0.0f, 0.0f,
                        0.0f, 0.0f, vp.MaxDepth - vp.MinDepth, 0.0f,
                        vp.TopLeftX + vp.Width * 0.5f, vp.Height * 0.5f + vp.TopLeftY, vp.MinDepth, 1.0f))
            ), XMMatrixInverse(NULL, XMLoadFloat4x4(&view_projection))
        )
    );
    return p;
}