#include "EditMenubar.h"

namespace {

    const char* ModeName(EditorType m)
    {
        switch (m)
        {
        case EditorType::Object: return "Object Mode";
        case EditorType::Edit:   return "Edit Mode";
        default:                 return "Unknown";
        }
    }


    bool IconToggleButton(const char* strId, const char* label, bool is_active,
        const ImVec2& size = ImVec2(22.0f, 22.0f))
    {
        ImGui::PushID(strId);

        if (is_active)
        {
            ImVec4 activeCol = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
            ImGui::PushStyleColor(ImGuiCol_Button, activeCol);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activeCol);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeCol);
        }

        bool clicked = ImGui::Button(label, size);

        if (is_active)
            ImGui::PopStyleColor(3);

        ImGui::PopID();
        return clicked;
    }

    struct SelectModeButton
    {
        MeshSelectMode mode;
        const char* glyph;     // swap for icon-font glyph / image UV later
        const char* tooltip;
        ImGuiKey       shortcut;  // Blender uses 1/2/3 in Edit Mode
    };

} // namespace

void DrawEditorModeToolbar(EditorToolbarState& state)
{
    // ---- 1. Mode-select dropdown ----
    // BeginCombo/Selectable instead of the one-liner ImGui::Combo() because
    // you'll likely want per-item icons or separators later (Blender's real
    // mode list groups entries with thin divider lines) — Selectable gives
    // you a per-row draw call to extend, a plain string array doesn't.
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::BeginCombo("##EditorMode", ModeName(state.mode)))
    {
        for (int i = 0; i < (int)EditorType::COUNT; i++)
        {
            EditorType m = (EditorType)i;
            bool isSelected = (state.mode == m);
            if (ImGui::Selectable(ModeName(m), isSelected))
                state.mode = m;
            if (isSelected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }


    if (state.mode != EditorType::Edit)
        return;

    ImGui::SameLine(0.0f, 8.0f); // wider gap = "this is a new group"

    static const SelectModeButton buttons[] = {
        { MeshSelectMode::Vertex, "V", "Vertex select", ImGuiKey_1 },
        { MeshSelectMode::Edge,   "E", "Edge select",   ImGuiKey_2 },
        { MeshSelectMode::Face,   "F", "Face select",   ImGuiKey_3 },
    };

    for (int i = 0; i < 3; i++)
    {
        const SelectModeButton& b = buttons[i];
        if (i > 0)
            ImGui::SameLine(0.0f, 2.0f); // tight gap = "same group"

        if (IconToggleButton(b.tooltip, b.glyph, state.selectMode == b.mode))
            state.selectMode = b.mode;

        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s (%d)", b.tooltip, i + 1);
    }

    // Optional: number-key shortcuts like Blender. Gate this on your own
    // "is the 3D viewport focused, not a text field" check — IsKeyPressed
    // alone would also fire while the user is typing in an unrelated input.
    if (/* yourViewportHasFocus() */ true)
        for (const auto& b : buttons)
            if (ImGui::IsKeyPressed(b.shortcut))
                state.selectMode = b.mode;
}