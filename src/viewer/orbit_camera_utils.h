#pragma once
#include "viewer/orbit_camera.h"

#include "compiled/warning_off.h"
#include <algorithm>
#include <cmath>
#include "compiled/warning_on.h"

namespace viewer
{
inline Vector3 GetCameraPosition(const OrbitCamera &camera)
{
    const Float cos_pitch = std::cos(camera.pitch);
    return Vector3{
        camera.target[0] + camera.distance * cos_pitch * std::sin(camera.yaw),
        camera.target[1] + camera.distance * std::sin(camera.pitch),
        camera.target[2] + camera.distance * cos_pitch * std::cos(camera.yaw)
    };
}

inline Matrix4 GetViewProjection(const OrbitCamera &camera, const Float aspect)
{
    const Float near_plane =
        std::max(camera.distance - camera.radius * 2.0f, camera.radius * 0.001f);
    const Float far_plane = camera.distance + camera.radius * 4.0f;
    const Matrix4 projection = MakePerspective(0.8f, aspect, near_plane, far_plane);
    const Matrix4 view = MakeLookAt(GetCameraPosition(camera), camera.target, {0.0f, 1.0f, 0.0f});
    return Multiply(projection, view);
}

inline void Orbit(OrbitCamera &camera, const Float delta_x, const Float delta_y)
{
    camera.yaw -= delta_x * 0.01f;
    camera.pitch = std::clamp(camera.pitch + delta_y * 0.01f, -1.55f, 1.55f);
}

inline void Zoom(OrbitCamera &camera, const Float wheel)
{
    camera.distance = std::clamp(
        camera.distance * std::pow(0.9f, wheel), camera.radius * 0.05f, camera.radius * 50.0f
    );
}

inline void Pan(OrbitCamera &camera, const Float delta_x, const Float delta_y)
{
    const Vector3 eye = GetCameraPosition(camera);
    const Vector3 forward = Normalize(Subtract(camera.target, eye));
    const Vector3 side = Normalize(Cross(forward, {0.0f, 1.0f, 0.0f}));
    const Vector3 up = Cross(side, forward);
    const Float scale = camera.distance * 0.0015f;
    for (size_t axis = 0; axis < 3; ++axis)
    {
        camera.target[axis] += (-side[axis] * delta_x + up[axis] * delta_y) * scale;
    }
}

inline void Frame(OrbitCamera &camera, const Vector3 &minimum, const Vector3 &maximum)
{
    for (size_t axis = 0; axis < 3; ++axis)
    {
        camera.target[axis] = (minimum[axis] + maximum[axis]) * 0.5f;
    }
    const Vector3 extent = Subtract(maximum, minimum);
    camera.radius = std::max(std::sqrt(Dot(extent, extent)) * 0.5f, 1e-4f);
    camera.distance = camera.radius * 2.6f;
    camera.yaw = 0.6f;
    camera.pitch = 0.4f;
}
} // namespace viewer
