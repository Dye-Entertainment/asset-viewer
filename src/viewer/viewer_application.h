#pragma once
#include "common/mesh_report.h"
#include "core/application.h"
#include "viewer/mesh_renderer.h"
#include "viewer/orbit_camera.h"
#include "viewer/view_settings.h"
#include "window/native_window_handle.h"

#include "compiled/warning_off.h"
#include <optional>
#include <string>
#include "compiled/warning_on.h"

namespace viewer
{
class ViewerApplication final : public core::Application
{
  public:
    Bool Initialize(const core::WindowInfo &window_info) override;
    void Update() override;
    void Destroy() override;

    void Frame();
    Bool LoadFile(const std::string &path);
    void SetViewMode(ViewMode mode);
    void SetHighlightIssues(Bool enabled);
    void SetShowNormals(Bool enabled);
    void SelectIssue(Int32 issue);
    void ResetCamera();
    void Resize(Int32 width, Int32 height);

    [[nodiscard]]
    static ViewerApplication *GetViewer();

  private:
    void HandleEvent(const void *event);
    void PublishReport() const;
    [[nodiscard]]
    Int32 GetIssueCount() const;

    MeshRenderer renderer;
    OrbitCamera camera;
    ViewSettings settings;
    std::optional<MeshFileReport> report;
    std::optional<::window::NativeWindowHandle> window;
    Bool rotating = false;
    Bool panning = false;
};
} // namespace viewer
