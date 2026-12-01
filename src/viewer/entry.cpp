#include "core/command_line.h"
#include "core/entry.h"
#include "viewer/viewer_application.h"

#include "compiled/warning_off.h"
#include <string>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include "compiled/warning_on.h"

#ifdef __EMSCRIPTEN__
EM_JS(void, NotifyViewerReady, (), {
    if (typeof Module.onViewerReady === "function")
    {
        Module.onViewerReady();
    }
});
#endif

namespace
{
std::string startFile;
COMMAND_LINE_OPTION("-file", startFile);
} // namespace

int core::entry()
{
    static viewer::ViewerApplication application;
    core::WindowInfo window_info;
    window_info.windowName = "Asset Viewer";
    window_info.windowSize = {1280, 800};
    if (application.Initialize(window_info))
    {
        if (!startFile.empty())
        {
            application.LoadFile(startFile);
        }
#ifdef __EMSCRIPTEN__
        NotifyViewerReady();
#endif
        application.Update();
    }
    application.Destroy();
    return 0;
}
