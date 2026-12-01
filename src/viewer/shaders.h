#pragma once

namespace viewer
{
inline constexpr const char *MESH_VERTEX_SHADER = R"(
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec3 aBarycentric;
layout(location = 4) in vec2 aFlags;
uniform mat4 uViewProjection;
uniform mat4 uModel;
out vec3 vWorldPosition;
out vec3 vWorldNormal;
out vec2 vUV;
out vec3 vBarycentric;
out vec2 vFlags;
void main()
{
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    vWorldNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vUV = aUV;
    vBarycentric = aBarycentric;
    vFlags = aFlags;
    gl_Position = uViewProjection * world;
}
)";

inline constexpr const char *MESH_FRAGMENT_SHADER = R"(
precision highp float;
in vec3 vWorldPosition;
in vec3 vWorldNormal;
in vec2 vUV;
in vec3 vBarycentric;
in vec2 vFlags;
uniform int uMode;
uniform int uHighlight;
uniform vec3 uCameraPosition;
out vec4 fragColor;
float EdgeFactor()
{
    vec3 width = fwidth(vBarycentric);
    vec3 edge = smoothstep(vec3(0.0), width * 1.5, vBarycentric);
    return 1.0 - min(min(edge.x, edge.y), edge.z);
}
void main()
{
    vec3 normal = normalize(vWorldNormal);
    vec3 view_direction = normalize(uCameraPosition - vWorldPosition);
    vec3 light_direction = normalize(vec3(0.4, 0.8, 0.5));
    float diffuse = max(dot(normal, light_direction), 0.0) * 0.6 +
                    max(dot(normal, view_direction), 0.0) * 0.4;
    vec3 base = vec3(0.78, 0.78, 0.8);
    vec3 color;
    if (uMode == 0)
    {
        color = base * (0.12 + 0.88 * diffuse);
        if (!gl_FrontFacing)
        {
            color = mix(color, vec3(0.55, 0.2, 0.65), 0.65);
        }
    }
    else if (uMode == 1)
    {
        color = normal * 0.5 + 0.5;
    }
    else if (uMode == 2)
    {
        vec3 fill = vec3(0.13, 0.14, 0.17) + base * 0.3 * diffuse;
        color = mix(fill, vec3(0.85, 0.95, 1.0), EdgeFactor());
    }
    else
    {
        if (vFlags.y < 0.5)
        {
            color = vec3(0.9, 0.0, 0.9) * (0.3 + 0.7 * diffuse);
        }
        else
        {
            vec2 cell = floor(vUV * 8.0);
            float checker = mod(cell.x + cell.y, 2.0);
            color = mix(vec3(fract(vUV), 0.15), vec3(checker), 0.35);
        }
    }
    if (uHighlight == 1 && vFlags.x > 0.5)
    {
        color = mix(color, vec3(1.0, 0.08, 0.08), 0.75);
    }
    fragColor = vec4(color, 1.0);
}
)";

inline constexpr const char *OVERLAY_VERTEX_SHADER = R"(
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aColor;
uniform mat4 uViewProjection;
uniform mat4 uModel;
uniform float uPointSize;
out vec3 vColor;
void main()
{
    vColor = aColor;
    gl_PointSize = uPointSize;
    gl_Position = uViewProjection * uModel * vec4(aPosition, 1.0);
}
)";

inline constexpr const char *OVERLAY_FRAGMENT_SHADER = R"(
precision highp float;
in vec3 vColor;
out vec4 fragColor;
void main()
{
    fragColor = vec4(vColor, 1.0);
}
)";
} // namespace viewer
