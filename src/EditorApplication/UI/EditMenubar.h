#pragma once
#include "imgui.h"
#include "DMesh.h"

enum class MeshSelectMode
{
    Vertex,
    Edge,
    Face,
    COUNT
};

struct EditorToolbarState
{
    EditorType     mode = EditorType::Object;
    MeshSelectMode selectMode = MeshSelectMode::Vertex;
};

// Draws the mode-select combo, and (only while in Edit Mode) the
// vertex/edge/face toggle group next to it. Call once per frame.
void DrawEditorModeToolbar(EditorToolbarState& state);