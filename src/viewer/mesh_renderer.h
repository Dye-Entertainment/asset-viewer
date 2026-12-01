#pragma once
#include "common/mesh_report.h"
#include "viewer/matrix_utils.h"
#include "viewer/view_settings.h"

#include "compiled/warning_off.h"
#include <glad/glad.h>
#include <vector>
#include "compiled/warning_on.h"

namespace viewer
{
struct GpuBuffer
{
    GLuint vertexArray = 0;
    GLuint buffer = 0;
    Int32 vertexCount = 0;
};

struct GpuPrimitive
{
    GpuBuffer triangles;
    GpuBuffer normalLines;
    GpuBuffer highlightPoints;
    std::vector<Float> triangleVertices;
    std::vector<Matrix4> instances;
};

class MeshRenderer final
{
  public:
    Bool Initialize();
    void Destroy();
    void Upload(const MeshFileReport &report);
    void SetHighlight(const MeshFileReport &report, Int32 selected_issue);
    void Draw(
        const Matrix4 &view_projection, const Vector3 &camera_position, const ViewSettings &settings
    ) const;

    [[nodiscard]]
    Bool GetBounds(Vector3 &minimum, Vector3 &maximum) const;

  private:
    void Clear();

    GLuint meshProgram = 0;
    GLuint overlayProgram = 0;
    std::vector<GpuPrimitive> primitives;
    Vector3 boundsMinimum{};
    Vector3 boundsMaximum{};
    Bool hasBounds = false;
};
} // namespace viewer
