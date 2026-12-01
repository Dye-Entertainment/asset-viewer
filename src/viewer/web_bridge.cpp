#ifdef __EMSCRIPTEN__
#include "viewer/viewer_application.h"

#include "compiled/warning_off.h"
#include <emscripten.h>
#include "compiled/warning_on.h"

extern "C"
{
    EMSCRIPTEN_KEEPALIVE int ViewerLoadFile(const char *path)
    {
        auto *viewer = viewer::ViewerApplication::GetViewer();
        return viewer != nullptr && viewer->LoadFile(path) ? 1 : 0;
    }

    EMSCRIPTEN_KEEPALIVE void ViewerSetViewMode(const int mode)
    {
        if (auto *viewer = viewer::ViewerApplication::GetViewer();
            viewer != nullptr && mode >= 0 && mode <= 3)
        {
            viewer->SetViewMode(static_cast<viewer::ViewMode>(mode));
        }
    }

    EMSCRIPTEN_KEEPALIVE void ViewerSetHighlightIssues(const int enabled)
    {
        if (auto *viewer = viewer::ViewerApplication::GetViewer())
        {
            viewer->SetHighlightIssues(enabled != 0);
        }
    }

    EMSCRIPTEN_KEEPALIVE void ViewerSetShowNormals(const int enabled)
    {
        if (auto *viewer = viewer::ViewerApplication::GetViewer())
        {
            viewer->SetShowNormals(enabled != 0);
        }
    }

    EMSCRIPTEN_KEEPALIVE void ViewerSelectIssue(const int issue)
    {
        if (auto *viewer = viewer::ViewerApplication::GetViewer())
        {
            viewer->SelectIssue(issue);
        }
    }

    EMSCRIPTEN_KEEPALIVE void ViewerResetCamera()
    {
        if (auto *viewer = viewer::ViewerApplication::GetViewer())
        {
            viewer->ResetCamera();
        }
    }

    EMSCRIPTEN_KEEPALIVE void ViewerResize(const int width, const int height)
    {
        if (auto *viewer = viewer::ViewerApplication::GetViewer())
        {
            viewer->Resize(width, height);
        }
    }
}
#endif
