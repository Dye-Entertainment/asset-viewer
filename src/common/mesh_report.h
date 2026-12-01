#pragma once
#include "platform/types.h"
#include "resource/mesh_validation.h"
#include "resource/validation/gltf_mesh_validation.h"

#include "compiled/warning_off.h"
#include <nlohmann/json.hpp>
#include <array>
#include <string>
#include <vector>
#include "compiled/warning_on.h"

namespace viewer
{
using Matrix4 = std::array<Float, 16>;

struct MeshFileReport
{
    std::string path;
    std::string status = "checked";
    std::string message;
    UInt64 meshCount = 0;
    std::vector<resource::GltfPrimitiveReport> primitives;
    std::vector<std::vector<Matrix4>> meshInstances;
};

[[nodiscard]]
Bool IsMeshFile(const std::string &path);

[[nodiscard]]
MeshFileReport CheckMeshFile(const std::string &path, const resource::MeshCheckLimits &limits);

[[nodiscard]]
UInt64 CountFileIssues(const MeshFileReport &report, resource::MeshIssueSeverity severity);

[[nodiscard]]
nlohmann::json ToJson(const MeshFileReport &report, size_t max_locations);
} // namespace viewer
