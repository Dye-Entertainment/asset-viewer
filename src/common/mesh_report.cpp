#include "mesh_report.h"
#include "resource/mesh_validation_utils.h"
#include "resource/validation/gltf_mesh_validation_utils.h"

#include "compiled/warning_off.h"
#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include "compiled/warning_on.h"

namespace
{
std::string GetLowerExtension(const std::string &path)
{
    auto extension = std::filesystem::path(path).extension().string();
    std::transform(
        extension.begin(), extension.end(), extension.begin(),
        [](const unsigned char character) { return static_cast<char>(std::tolower(character)); }
    );
    return extension;
}

viewer::Matrix4 ToMatrix(const fastgltf::math::fmat4x4 &matrix)
{
    viewer::Matrix4 result{};
    for (size_t column = 0; column < 4; ++column)
    {
        for (size_t row = 0; row < 4; ++row)
        {
            result[column * 4 + row] = matrix[column][row];
        }
    }
    return result;
}

viewer::Matrix4 Identity()
{
    return ToMatrix(fastgltf::math::fmat4x4());
}

void CollectInstances(const fastgltf::Asset &asset, viewer::MeshFileReport &report)
{
    report.meshInstances.assign(asset.meshes.size(), {});
    if (!asset.scenes.empty())
    {
        const size_t scene = asset.defaultScene.has_value() ? asset.defaultScene.value() : 0;
        fastgltf::iterateSceneNodes(
            asset, std::min(scene, asset.scenes.size() - 1), fastgltf::math::fmat4x4(),
            [&](const fastgltf::Node &node, const fastgltf::math::fmat4x4 &matrix)
            {
                if (node.meshIndex.has_value() && node.meshIndex.value() < asset.meshes.size())
                {
                    report.meshInstances[node.meshIndex.value()].push_back(ToMatrix(matrix));
                }
            }
        );
    }
    for (auto &instances : report.meshInstances)
    {
        if (instances.empty())
        {
            instances.push_back(Identity());
        }
    }
}

std::vector<UInt32> LimitLocations(const std::vector<UInt32> &locations, const size_t max_count)
{
    const auto count = std::min(locations.size(), max_count);
    return std::vector<UInt32>(locations.begin(), locations.begin() + count);
}
} // namespace

namespace viewer
{
Bool IsMeshFile(const std::string &path)
{
    const auto extension = GetLowerExtension(path);
    return extension == ".gltf" || extension == ".glb";
}

MeshFileReport CheckMeshFile(const std::string &path, const resource::MeshCheckLimits &limits)
{
    MeshFileReport report;
    report.path = path;
    if (!IsMeshFile(path))
    {
        report.status = "skipped";
        report.message = "only .gltf and .glb files are checked";
        return report;
    }

    auto data = fastgltf::GltfDataBuffer::FromPath(path);
    if (data.error() != fastgltf::Error::None)
    {
        report.status = "failed";
        report.message = std::string(fastgltf::getErrorMessage(data.error()));
        return report;
    }

    fastgltf::Parser parser(fastgltf::Extensions::KHR_lights_punctual);
    auto asset = parser.loadGltf(
        data.get(), std::filesystem::path(path).parent_path(),
        fastgltf::Options::LoadExternalBuffers,
        fastgltf::Category::Buffers | fastgltf::Category::BufferViews |
            fastgltf::Category::Accessors | fastgltf::Category::Meshes |
            fastgltf::Category::Materials | fastgltf::Category::Nodes | fastgltf::Category::Skins |
            fastgltf::Category::Scenes | fastgltf::Category::Asset
    );
    if (asset.error() != fastgltf::Error::None)
    {
        report.status = "failed";
        report.message = std::string(fastgltf::getErrorMessage(asset.error()));
        return report;
    }

    report.meshCount = asset->meshes.size();
    report.primitives = resource::CheckGltfMeshes(asset.get(), limits);
    CollectInstances(asset.get(), report);
    return report;
}

UInt64 CountFileIssues(const MeshFileReport &report, const resource::MeshIssueSeverity severity)
{
    UInt64 count = report.status == "failed" && severity == resource::MeshIssueSeverity::FAILURE;
    for (const auto &primitive : report.primitives)
    {
        count += resource::CountMeshIssues(primitive.issues, severity);
    }
    return count;
}

nlohmann::json ToJson(const MeshFileReport &report, const size_t max_locations)
{
    UInt64 vertices = 0;
    UInt64 triangles = 0;
    for (const auto &primitive : report.primitives)
    {
        vertices += primitive.data.positions.size() / 3;
        triangles += primitive.data.indices.size() / 3;
    }

    nlohmann::json json{
        {"path", report.path},
        {"status", report.status},
        {"message", report.message},
        {"meshes", report.meshCount},
        {"primitives", report.primitives.size()},
        {"vertices", vertices},
        {"triangles", triangles},
        {"errors", CountFileIssues(report, resource::MeshIssueSeverity::FAILURE)},
        {"warnings", CountFileIssues(report, resource::MeshIssueSeverity::WARNING)},
        {"issues", nlohmann::json::array()}
    };
    for (size_t primitive_index = 0; primitive_index < report.primitives.size(); ++primitive_index)
    {
        const auto &primitive = report.primitives[primitive_index];
        for (const auto &issue : primitive.issues)
        {
            json["issues"].push_back(
                {{"mesh", primitive.meshIndex},
                 {"meshName", primitive.meshName},
                 {"primitive", primitive.primitiveIndex},
                 {"primitiveReport", primitive_index},
                 {"severity", resource::GetMeshIssueSeverityName(issue.severity)},
                 {"type", resource::GetMeshIssueTypeName(issue.type)},
                 {"count", issue.count},
                 {"message", issue.message},
                 {"vertices", LimitLocations(issue.vertices, max_locations)},
                 {"triangles", LimitLocations(issue.triangles, max_locations)},
                 {"locationsTruncated",
                  issue.vertices.size() > max_locations || issue.triangles.size() > max_locations}}
            );
        }
    }
    return json;
}
} // namespace viewer
