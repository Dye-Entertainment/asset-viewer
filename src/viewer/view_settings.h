#pragma once
#include "platform/types.h"

namespace viewer
{
enum class ViewMode : UInt8
{
    Lit,
    Normals,
    Wireframe,
    UV
};

struct ViewSettings
{
    ViewMode mode = ViewMode::Lit;
    Bool highlightIssues = true;
    Bool showNormals = false;
    Int32 selectedIssue = -1;
};
} // namespace viewer
