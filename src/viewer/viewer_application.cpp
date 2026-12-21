#include "viewer_application.h"
#include "graphics/graphics_api.h"
#include "opengl/graphics/graphics_api.h"
#include "sdl/window/window_backend.h"
#include "sdl/window/window_manager_backend.h"
#include "utils/logger.h"
#include "viewer/orbit_camera_utils.h"
#include "window/window_manager.h"

#include "compiled/warning_off.h"
#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <algorithm>
#include <iostream>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include "compiled/warning_on.h"

#ifdef __EMSCRIPTEN__
EM_JS(void, PublishReportToPage, (const char *json), {
    if (typeof Module.onViewerReport === "function")
    {
        Module.onViewerReport(JSON.parse(UTF8ToString(json)));
    }
});
#endif

namespace
{
constexpr size_t MAX_REPORTED_LOCATIONS = 1000;
viewer::ViewerApplication *viewerInstance = nullptr;

#ifdef __EMSCRIPTEN__
void FrameCallback(void *application)
{
    static_cast<viewer::ViewerApplication *>(application)->Frame();
}
#endif
} // namespace

namespace viewer
{
Bool ViewerApplication::Initialize(const core::WindowInfo &window_info)
{
    viewerInstance = this;
#ifdef __EMSCRIPTEN__
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");
#endif
    graphics::IGraphicsAPI::CreateInstance(new graphics::opengl::GraphicsAPI());
    ::window::Manager::CreateInstance(
        new ::window::Manager(new sdl::window::WindowManagerBackend())
    );
    if (!::window::Manager::GetInstance()->Initialize())
    {
        LOGERROR("Failed to initialize the window manager");
        return false;
    }
    const auto handle = ::window::Manager::GetInstance()->CreateWindow(
        window_info.windowName, window_info.windowSize.x, window_info.windowSize.y
    );
    if (!handle.has_value())
    {
        LOGERROR("Failed to create the viewer window");
        return false;
    }
    window = handle.value();

#ifdef __EMSCRIPTEN__
    if (!gladLoadGLES2Loader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)))
#else
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)))
#endif
    {
        LOGERROR("Failed to load OpenGL functions");
        return false;
    }
    if (!renderer.Initialize())
    {
        return false;
    }

    ::window::Manager::GetInstance()->AddWindowMessageListener(
        [this](const ::window::WindowMessage message)
        {
            if (message.windowBackendName == "sdl")
            {
                HandleEvent(message.backendData);
            }
        }
    );
    return true;
}

ViewerApplication *ViewerApplication::GetViewer()
{
    return viewerInstance;
}

void ViewerApplication::Update()
{
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(&FrameCallback, this, 0, 1);
#else
    while (canKeepRunning)
    {
        Frame();
    }
#endif
}

void ViewerApplication::Frame()
{
    canKeepRunning &= ::window::Manager::GetInstance()->Update();

    const auto &sdl_window = ::window::Manager::GetInstance()->GetWindow(window.value());
    auto *backend = static_cast<sdl::window::WindowBackend *>(sdl_window.backend);
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(backend->sdlWindow, &width, &height);
    width = std::max(width, 1);
    height = std::max(height, 1);

    glViewport(0, 0, width, height);
    glClearColor(0.09f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    const Matrix4 view_projection =
        GetViewProjection(camera, static_cast<Float>(width) / static_cast<Float>(height));
    renderer.Draw(view_projection, GetCameraPosition(camera), settings);

    ::window::Manager::GetInstance()->SwapBuffers();
}

void ViewerApplication::HandleEvent(const void *event_data)
{
    const auto &event = *static_cast<const SDL_Event *>(event_data);
    switch (event.type)
    {
    case SDL_EVENT_QUIT:
        Quit();
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    {
        const Bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (event.button.button == SDL_BUTTON_LEFT)
        {
            rotating = down;
        }
        else if (
            event.button.button == SDL_BUTTON_RIGHT || event.button.button == SDL_BUTTON_MIDDLE
        )
        {
            panning = down;
        }
        break;
    }
    case SDL_EVENT_MOUSE_MOTION:
        if (rotating && (SDL_GetModState() & SDL_KMOD_SHIFT) == 0)
        {
            Orbit(camera, event.motion.xrel, event.motion.yrel);
        }
        else if (rotating || panning)
        {
            Pan(camera, event.motion.xrel, event.motion.yrel);
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        Zoom(camera, event.wheel.y);
        break;
#ifndef __EMSCRIPTEN__
    case SDL_EVENT_KEY_DOWN:
        switch (event.key.key)
        {
        case SDLK_1:
            SetViewMode(ViewMode::Lit);
            break;
        case SDLK_2:
            SetViewMode(ViewMode::Normals);
            break;
        case SDLK_3:
            SetViewMode(ViewMode::Wireframe);
            break;
        case SDLK_4:
            SetViewMode(ViewMode::UV);
            break;
        case SDLK_H:
            SetHighlightIssues(!settings.highlightIssues);
            break;
        case SDLK_N:
            SetShowNormals(!settings.showNormals);
            break;
        case SDLK_F:
            ResetCamera();
            break;
        case SDLK_RIGHTBRACKET:
            SelectIssue(
                settings.selectedIssue + 1 < GetIssueCount() ? settings.selectedIssue + 1 : -1
            );
            break;
        case SDLK_LEFTBRACKET:
            SelectIssue(
                settings.selectedIssue < 0 ? GetIssueCount() - 1 : settings.selectedIssue - 1
            );
            break;
        case SDLK_ESCAPE:
            Quit();
            break;
        default:
            break;
        }
        break;
#endif
    default:
        break;
    }
}

Bool ViewerApplication::LoadFile(const std::string &path)
{
    report = CheckMeshFile(path, resource::MeshCheckLimits{});
    settings.selectedIssue = -1;
    renderer.Upload(report.value());
    ResetCamera();
    PublishReport();
    return report->status == "checked";
}

void ViewerApplication::PublishReport() const
{
    if (!report.has_value())
    {
        return;
    }
    const auto json = ToJson(report.value(), MAX_REPORTED_LOCATIONS).dump();
#ifdef __EMSCRIPTEN__
    PublishReportToPage(json.c_str());
#else
    std::cout << json << std::endl;
#endif
}

Int32 ViewerApplication::GetIssueCount() const
{
    if (!report.has_value())
    {
        return 0;
    }
    size_t count = 0;
    for (const auto &primitive : report->primitives)
    {
        count += primitive.issues.size();
    }
    return static_cast<Int32>(count);
}

void ViewerApplication::SetViewMode(const ViewMode mode)
{
    settings.mode = mode;
}

void ViewerApplication::SetHighlightIssues(const Bool enabled)
{
    settings.highlightIssues = enabled;
}

void ViewerApplication::SetShowNormals(const Bool enabled)
{
    settings.showNormals = enabled;
}

void ViewerApplication::SelectIssue(const Int32 issue)
{
    settings.selectedIssue = issue < GetIssueCount() ? issue : -1;
    if (report.has_value())
    {
        renderer.SetHighlight(report.value(), settings.selectedIssue);
    }
}

void ViewerApplication::ResetCamera()
{
    Vector3 minimum{};
    Vector3 maximum{};
    if (renderer.GetBounds(minimum, maximum))
    {
        viewer::Frame(camera, minimum, maximum);
    }
}

void ViewerApplication::Resize(const Int32 width, const Int32 height)
{
    if (!window.has_value() || width <= 0 || height <= 0)
    {
        return;
    }
    const auto &sdl_window = ::window::Manager::GetInstance()->GetWindow(window.value());
    SDL_SetWindowSize(
        static_cast<sdl::window::WindowBackend *>(sdl_window.backend)->sdlWindow, width, height
    );
}

void ViewerApplication::Destroy()
{
    renderer.Destroy();
    viewerInstance = nullptr;
}
} // namespace viewer
