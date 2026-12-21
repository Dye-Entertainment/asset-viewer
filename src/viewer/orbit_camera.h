#pragma once
#include "viewer/matrix_utils.h"

namespace viewer
{
struct OrbitCamera
{
    Vector3 target{0.0f, 0.0f, 0.0f};
    Float yaw = 0.6f;
    Float pitch = 0.4f;
    Float distance = 3.0f;
    Float radius = 1.0f;
};
} // namespace viewer
