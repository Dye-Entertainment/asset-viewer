#pragma once
#include "common/mesh_report.h"

#include "compiled/warning_off.h"
#include <array>
#include <cmath>
#include "compiled/warning_on.h"

namespace viewer
{
using Vector3 = std::array<Float, 3>;

inline Matrix4 MakeIdentity()
{
    return Matrix4{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
}

inline Matrix4 Multiply(const Matrix4 &left, const Matrix4 &right)
{
    Matrix4 result{};
    for (size_t column = 0; column < 4; ++column)
    {
        for (size_t row = 0; row < 4; ++row)
        {
            Float sum = 0.0f;
            for (size_t k = 0; k < 4; ++k)
            {
                sum += left[k * 4 + row] * right[column * 4 + k];
            }
            result[column * 4 + row] = sum;
        }
    }
    return result;
}

inline Vector3 TransformPoint(const Matrix4 &matrix, const Vector3 &point)
{
    Vector3 result{};
    for (size_t row = 0; row < 3; ++row)
    {
        result[row] = matrix[row] * point[0] + matrix[4 + row] * point[1] +
                      matrix[8 + row] * point[2] + matrix[12 + row];
    }
    return result;
}

inline Vector3 Subtract(const Vector3 &a, const Vector3 &b)
{
    return Vector3{a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

inline Vector3 Cross(const Vector3 &a, const Vector3 &b)
{
    return Vector3{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

inline Float Dot(const Vector3 &a, const Vector3 &b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline Vector3 Normalize(const Vector3 &value)
{
    const Float length = std::sqrt(Dot(value, value));
    if (!(length > 0.0f))
    {
        return Vector3{0.0f, 0.0f, 1.0f};
    }
    return Vector3{value[0] / length, value[1] / length, value[2] / length};
}

inline Matrix4 MakePerspective(
    const Float vertical_fov, const Float aspect, const Float near_plane, const Float far_plane
)
{
    const Float focal = 1.0f / std::tan(vertical_fov * 0.5f);
    Matrix4 result{};
    result[0] = focal / aspect;
    result[5] = focal;
    result[10] = (far_plane + near_plane) / (near_plane - far_plane);
    result[11] = -1.0f;
    result[14] = 2.0f * far_plane * near_plane / (near_plane - far_plane);
    return result;
}

inline Matrix4 MakeLookAt(const Vector3 &eye, const Vector3 &target, const Vector3 &up)
{
    const Vector3 forward = Normalize(Subtract(target, eye));
    const Vector3 side = Normalize(Cross(forward, up));
    const Vector3 camera_up = Cross(side, forward);
    Matrix4 result = MakeIdentity();
    result[0] = side[0];
    result[4] = side[1];
    result[8] = side[2];
    result[1] = camera_up[0];
    result[5] = camera_up[1];
    result[9] = camera_up[2];
    result[2] = -forward[0];
    result[6] = -forward[1];
    result[10] = -forward[2];
    result[12] = -Dot(side, eye);
    result[13] = -Dot(camera_up, eye);
    result[14] = Dot(forward, eye);
    return result;
}
} // namespace viewer
