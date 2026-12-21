#include "mesh_renderer.h"
#include "viewer/shaders.h"
#include "utils/logger.h"

#include "compiled/warning_off.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include "compiled/warning_on.h"

namespace
{
constexpr size_t TRIANGLE_STRIDE = 13;
constexpr size_t FLAG_OFFSET = 11;
constexpr size_t OVERLAY_STRIDE = 6;

#ifdef __EMSCRIPTEN__
constexpr const char *SHADER_HEADER = "#version 300 es\n";
#else
constexpr const char *SHADER_HEADER = "#version 330 core\n";
#endif

GLuint CompileShader(const GLenum type, const char *source)
{
    const GLuint shader = glCreateShader(type);
    const char *sources[] = {SHADER_HEADER, source};
    glShaderSource(shader, 2, sources, nullptr);
    glCompileShader(shader);
    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE)
    {
        char log[2048] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        LOGERROR("Shader compilation failed: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint LinkProgram(const char *vertex_source, const char *fragment_source)
{
    const GLuint vertex_shader = CompileShader(GL_VERTEX_SHADER, vertex_source);
    const GLuint fragment_shader = CompileShader(GL_FRAGMENT_SHADER, fragment_source);
    if (vertex_shader == 0 || fragment_shader == 0)
    {
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        return 0;
    }
    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    GLint status = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status != GL_TRUE)
    {
        char log[2048] = {};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        LOGERROR("Shader program link failed: %s", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

void SetAttribute(const GLuint location, const GLint size, const size_t stride, const size_t offset)
{
    glEnableVertexAttribArray(location);
    glVertexAttribPointer(
        location, size, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(stride * sizeof(Float)),
        reinterpret_cast<const void *>(offset * sizeof(Float))
    );
}

void UploadBuffer(
    viewer::GpuBuffer &buffer, const std::vector<Float> &vertices, const size_t stride,
    const Bool triangles
)
{
    if (buffer.vertexArray == 0)
    {
        glGenVertexArrays(1, &buffer.vertexArray);
        glGenBuffers(1, &buffer.buffer);
    }
    glBindVertexArray(buffer.vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, buffer.buffer);
    glBufferData(
        GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Float)),
        vertices.empty() ? nullptr : vertices.data(), GL_DYNAMIC_DRAW
    );
    if (triangles)
    {
        SetAttribute(0, 3, stride, 0);
        SetAttribute(1, 3, stride, 3);
        SetAttribute(2, 2, stride, 6);
        SetAttribute(3, 3, stride, 8);
        SetAttribute(4, 2, stride, FLAG_OFFSET);
    }
    else
    {
        SetAttribute(0, 3, stride, 0);
        SetAttribute(1, 3, stride, 3);
    }
    glBindVertexArray(0);
    buffer.vertexCount = static_cast<Int32>(vertices.size() / stride);
}

void DeleteBuffer(viewer::GpuBuffer &buffer)
{
    if (buffer.vertexArray != 0)
    {
        glDeleteVertexArrays(1, &buffer.vertexArray);
        glDeleteBuffers(1, &buffer.buffer);
    }
    buffer = viewer::GpuBuffer{};
}

Bool IsFinite(const viewer::Vector3 &value)
{
    return std::isfinite(value[0]) && std::isfinite(value[1]) && std::isfinite(value[2]);
}

viewer::Vector3 GetPosition(const resource::MeshPrimitiveData &data, const UInt32 vertex)
{
    return viewer::Vector3{
        data.positions[vertex * 3], data.positions[vertex * 3 + 1], data.positions[vertex * 3 + 2]
    };
}

void AppendOverlayVertex(
    std::vector<Float> &vertices, const viewer::Vector3 &position, const viewer::Vector3 &color
)
{
    vertices.insert(
        vertices.end(), {position[0], position[1], position[2], color[0], color[1], color[2]}
    );
}
} // namespace

namespace viewer
{
Bool MeshRenderer::Initialize()
{
    meshProgram = LinkProgram(MESH_VERTEX_SHADER, MESH_FRAGMENT_SHADER);
    overlayProgram = LinkProgram(OVERLAY_VERTEX_SHADER, OVERLAY_FRAGMENT_SHADER);
#ifndef __EMSCRIPTEN__
    glEnable(GL_PROGRAM_POINT_SIZE);
#endif
    return meshProgram != 0 && overlayProgram != 0;
}

void MeshRenderer::Destroy()
{
    Clear();
    glDeleteProgram(meshProgram);
    glDeleteProgram(overlayProgram);
    meshProgram = 0;
    overlayProgram = 0;
}

void MeshRenderer::Clear()
{
    for (auto &primitive : primitives)
    {
        DeleteBuffer(primitive.triangles);
        DeleteBuffer(primitive.normalLines);
        DeleteBuffer(primitive.highlightPoints);
    }
    primitives.clear();
    hasBounds = false;
}

void MeshRenderer::Upload(const MeshFileReport &report)
{
    Clear();

    Vector3 minimum{
        std::numeric_limits<Float>::max(), std::numeric_limits<Float>::max(),
        std::numeric_limits<Float>::max()
    };
    Vector3 maximum{
        std::numeric_limits<Float>::lowest(), std::numeric_limits<Float>::lowest(),
        std::numeric_limits<Float>::lowest()
    };
    for (const auto &primitive : report.primitives)
    {
        if (primitive.meshIndex >= report.meshInstances.size())
        {
            continue;
        }
        const auto vertex_count = primitive.data.positions.size() / 3;
        for (const auto &instance : report.meshInstances[primitive.meshIndex])
        {
            for (UInt32 vertex = 0; vertex < vertex_count; ++vertex)
            {
                const Vector3 world = TransformPoint(instance, GetPosition(primitive.data, vertex));
                if (!IsFinite(world))
                {
                    continue;
                }
                hasBounds = true;
                for (size_t axis = 0; axis < 3; ++axis)
                {
                    minimum[axis] = std::min(minimum[axis], world[axis]);
                    maximum[axis] = std::max(maximum[axis], world[axis]);
                }
            }
        }
    }
    boundsMinimum = minimum;
    boundsMaximum = maximum;
    const Vector3 extent = Subtract(maximum, minimum);
    const Float normal_length =
        hasBounds ? std::max(std::sqrt(Dot(extent, extent)) * 0.03f, 1e-4f) : 0.05f;

    for (const auto &primitive : report.primitives)
    {
        GpuPrimitive gpu;
        if (primitive.meshIndex < report.meshInstances.size())
        {
            gpu.instances = report.meshInstances[primitive.meshIndex];
        }
        const auto &data = primitive.data;
        const auto vertex_count = data.positions.size() / 3;
        const Bool has_normals = data.normals.size() == vertex_count * 3;
        const Bool has_uvs = data.uvs.size() == vertex_count * 2;
        const Float uv_flag = has_uvs ? 1.0f : 0.0f;

        for (size_t index = 0; index + 3 <= data.indices.size(); index += 3)
        {
            const UInt32 corners[3] = {
                data.indices[index], data.indices[index + 1], data.indices[index + 2]
            };
            if (corners[0] >= vertex_count || corners[1] >= vertex_count ||
                corners[2] >= vertex_count)
            {
                gpu.triangleVertices.insert(gpu.triangleVertices.end(), TRIANGLE_STRIDE * 3, 0.0f);
                continue;
            }
            const Vector3 face_normal = Normalize(Cross(
                Subtract(GetPosition(data, corners[1]), GetPosition(data, corners[0])),
                Subtract(GetPosition(data, corners[2]), GetPosition(data, corners[0]))
            ));
            for (UInt32 corner = 0; corner < 3; ++corner)
            {
                const UInt32 vertex = corners[corner];
                const Vector3 position = GetPosition(data, vertex);
                const Vector3 normal =
                    has_normals
                        ? Vector3{data.normals[vertex * 3], data.normals[vertex * 3 + 1], data.normals[vertex * 3 + 2]}
                        : face_normal;
                const Float u = has_uvs ? data.uvs[vertex * 2] : 0.0f;
                const Float v = has_uvs ? data.uvs[vertex * 2 + 1] : 0.0f;
                gpu.triangleVertices.insert(
                    gpu.triangleVertices.end(),
                    {position[0], position[1], position[2], normal[0], normal[1], normal[2], u, v,
                     corner == 0 ? 1.0f : 0.0f, corner == 1 ? 1.0f : 0.0f,
                     corner == 2 ? 1.0f : 0.0f, 0.0f, uv_flag}
                );
            }
        }
        UploadBuffer(gpu.triangles, gpu.triangleVertices, TRIANGLE_STRIDE, true);

        std::vector<Float> lines;
        if (has_normals)
        {
            for (UInt32 vertex = 0; vertex < vertex_count; ++vertex)
            {
                const Vector3 position = GetPosition(data, vertex);
                const Vector3 normal = Normalize(
                    {data.normals[vertex * 3], data.normals[vertex * 3 + 1],
                     data.normals[vertex * 3 + 2]}
                );
                const Vector3 tip{
                    position[0] + normal[0] * normal_length,
                    position[1] + normal[1] * normal_length, position[2] + normal[2] * normal_length
                };
                AppendOverlayVertex(lines, position, {0.2f, 0.55f, 1.0f});
                AppendOverlayVertex(lines, tip, {0.3f, 1.0f, 0.4f});
            }
        }
        UploadBuffer(gpu.normalLines, lines, OVERLAY_STRIDE, false);
        UploadBuffer(gpu.highlightPoints, {}, OVERLAY_STRIDE, false);
        primitives.push_back(std::move(gpu));
    }
    SetHighlight(report, -1);
}

void MeshRenderer::SetHighlight(const MeshFileReport &report, const Int32 selected_issue)
{
    Int32 issue_index = 0;
    for (size_t primitive_index = 0;
         primitive_index < report.primitives.size() && primitive_index < primitives.size();
         ++primitive_index)
    {
        const auto &primitive = report.primitives[primitive_index];
        auto &gpu = primitives[primitive_index];
        const auto &data = primitive.data;
        const auto vertex_count = data.positions.size() / 3;
        const auto triangle_count = gpu.triangleVertices.size() / (TRIANGLE_STRIDE * 3);

        for (size_t vertex = 0; vertex < gpu.triangleVertices.size() / TRIANGLE_STRIDE; ++vertex)
        {
            gpu.triangleVertices[vertex * TRIANGLE_STRIDE + FLAG_OFFSET] = 0.0f;
        }

        std::vector<Float> points;
        for (const auto &issue : primitive.issues)
        {
            const Bool selected = selected_issue < 0 || selected_issue == issue_index;
            ++issue_index;
            if (!selected)
            {
                continue;
            }
            for (const UInt32 triangle : issue.triangles)
            {
                if (triangle >= triangle_count)
                {
                    continue;
                }
                for (size_t corner = 0; corner < 3; ++corner)
                {
                    gpu.triangleVertices[(triangle * 3 + corner) * TRIANGLE_STRIDE + FLAG_OFFSET] =
                        1.0f;
                    const UInt32 vertex = data.indices[triangle * 3 + corner];
                    if (vertex < vertex_count)
                    {
                        AppendOverlayVertex(points, GetPosition(data, vertex), {1.0f, 0.55f, 0.1f});
                    }
                }
            }
            for (const UInt32 vertex : issue.vertices)
            {
                if (vertex < vertex_count)
                {
                    AppendOverlayVertex(points, GetPosition(data, vertex), {1.0f, 0.95f, 0.1f});
                }
            }
        }

        glBindBuffer(GL_ARRAY_BUFFER, gpu.triangles.buffer);
        if (!gpu.triangleVertices.empty())
        {
            glBufferSubData(
                GL_ARRAY_BUFFER, 0,
                static_cast<GLsizeiptr>(gpu.triangleVertices.size() * sizeof(Float)),
                gpu.triangleVertices.data()
            );
        }
        UploadBuffer(gpu.highlightPoints, points, OVERLAY_STRIDE, false);
    }
}

void MeshRenderer::Draw(
    const Matrix4 &view_projection, const Vector3 &camera_position, const ViewSettings &settings
) const
{
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glUseProgram(meshProgram);
    glUniformMatrix4fv(
        glGetUniformLocation(meshProgram, "uViewProjection"), 1, GL_FALSE, view_projection.data()
    );
    glUniform3f(
        glGetUniformLocation(meshProgram, "uCameraPosition"), camera_position[0],
        camera_position[1], camera_position[2]
    );
    glUniform1i(glGetUniformLocation(meshProgram, "uMode"), static_cast<GLint>(settings.mode));
    glUniform1i(glGetUniformLocation(meshProgram, "uHighlight"), settings.highlightIssues ? 1 : 0);
    const GLint mesh_model = glGetUniformLocation(meshProgram, "uModel");
    for (const auto &primitive : primitives)
    {
        glBindVertexArray(primitive.triangles.vertexArray);
        for (const auto &instance : primitive.instances)
        {
            glUniformMatrix4fv(mesh_model, 1, GL_FALSE, instance.data());
            glDrawArrays(GL_TRIANGLES, 0, primitive.triangles.vertexCount);
        }
    }

    glUseProgram(overlayProgram);
    glUniformMatrix4fv(
        glGetUniformLocation(overlayProgram, "uViewProjection"), 1, GL_FALSE, view_projection.data()
    );
    const GLint overlay_model = glGetUniformLocation(overlayProgram, "uModel");
    const GLint point_size = glGetUniformLocation(overlayProgram, "uPointSize");
    glUniform1f(point_size, 7.0f);
    if (settings.showNormals)
    {
        for (const auto &primitive : primitives)
        {
            glBindVertexArray(primitive.normalLines.vertexArray);
            for (const auto &instance : primitive.instances)
            {
                glUniformMatrix4fv(overlay_model, 1, GL_FALSE, instance.data());
                glDrawArrays(GL_LINES, 0, primitive.normalLines.vertexCount);
            }
        }
    }
    if (settings.highlightIssues)
    {
        glDisable(GL_DEPTH_TEST);
        for (const auto &primitive : primitives)
        {
            glBindVertexArray(primitive.highlightPoints.vertexArray);
            for (const auto &instance : primitive.instances)
            {
                glUniformMatrix4fv(overlay_model, 1, GL_FALSE, instance.data());
                glDrawArrays(GL_POINTS, 0, primitive.highlightPoints.vertexCount);
            }
        }
        glEnable(GL_DEPTH_TEST);
    }
    glBindVertexArray(0);
}

Bool MeshRenderer::GetBounds(Vector3 &minimum, Vector3 &maximum) const
{
    minimum = boundsMinimum;
    maximum = boundsMaximum;
    return hasBounds;
}
} // namespace viewer
