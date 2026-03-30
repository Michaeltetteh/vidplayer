#include "theme.hpp"
#include "imgui/imgui.h"

void apply_cinema_dark_theme()
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* c = style.Colors;

    // Geometry
    style.WindowPadding       = ImVec2(10.f, 10.f);
    style.FramePadding        = ImVec2( 6.f,  4.f);
    style.ItemSpacing         = ImVec2( 8.f,  5.f);
    style.ItemInnerSpacing    = ImVec2( 5.f,  4.f);
    style.IndentSpacing       = 18.f;
    style.ScrollbarSize       = 11.f;
    style.GrabMinSize         = 8.f;

    style.WindowBorderSize    = 1.f;
    style.ChildBorderSize     = 1.f;
    style.PopupBorderSize     = 1.f;
    style.FrameBorderSize     = 0.f;
    style.TabBorderSize       = 0.f;

    style.WindowRounding      = 6.f;
    style.ChildRounding       = 5.f;
    style.FrameRounding       = 4.f;
    style.PopupRounding       = 5.f;
    style.ScrollbarRounding   = 6.f;
    style.GrabRounding        = 4.f;
    style.TabRounding         = 4.f;

    // Palette 
    constexpr ImVec4 kAccent      = { 0.10f, 0.72f, 0.80f, 1.00f }; // teal
    constexpr ImVec4 kAccentHov   = { 0.18f, 0.85f, 0.92f, 1.00f };
    constexpr ImVec4 kAccentAct   = { 0.07f, 0.58f, 0.65f, 1.00f };
    constexpr ImVec4 kBg0         = { 0.06f, 0.07f, 0.09f, 1.00f };
    constexpr ImVec4 kBg1         = { 0.09f, 0.10f, 0.14f, 1.00f };
    constexpr ImVec4 kBg2         = { 0.12f, 0.14f, 0.18f, 1.00f };
    constexpr ImVec4 kBg2Hov      = { 0.16f, 0.19f, 0.25f, 1.00f };
    constexpr ImVec4 kBg2Act      = { 0.20f, 0.24f, 0.32f, 1.00f };
    constexpr ImVec4 kBorder      = { 0.18f, 0.22f, 0.30f, 1.00f };

    // Text 
    c[ImGuiCol_Text]                  = { 0.88f, 0.92f, 0.96f, 1.00f };
    c[ImGuiCol_TextDisabled]          = { 0.38f, 0.42f, 0.50f, 1.00f };

    // Backgrounds 
    c[ImGuiCol_WindowBg]              = kBg0;
    c[ImGuiCol_ChildBg]               = kBg1;
    c[ImGuiCol_PopupBg]               = { 0.09f, 0.10f, 0.14f, 0.97f };

    // Borders 
    c[ImGuiCol_Border]                = kBorder;
    c[ImGuiCol_BorderShadow]          = { 0.00f, 0.00f, 0.00f, 0.00f };

    // Frame 
    c[ImGuiCol_FrameBg]               = kBg2;
    c[ImGuiCol_FrameBgHovered]        = kBg2Hov;
    c[ImGuiCol_FrameBgActive]         = kBg2Act;

    // Title bar 
    c[ImGuiCol_TitleBg]               = { 0.04f, 0.05f, 0.07f, 1.00f };
    c[ImGuiCol_TitleBgActive]         = kBg0;
    c[ImGuiCol_TitleBgCollapsed]      = { 0.04f, 0.05f, 0.07f, 0.75f };

    // Menu bar 
    c[ImGuiCol_MenuBarBg]             = kBg0;

    // Scrollbar 
    c[ImGuiCol_ScrollbarBg]           = { 0.04f, 0.05f, 0.07f, 1.00f };
    c[ImGuiCol_ScrollbarGrab]         = { 0.18f, 0.20f, 0.27f, 1.00f };
    c[ImGuiCol_ScrollbarGrabHovered]  = { kAccent.x, kAccent.y, kAccent.z, 0.65f };
    c[ImGuiCol_ScrollbarGrabActive]   = kAccent;

    // Check mark 
    c[ImGuiCol_CheckMark]             = kAccent;

    // Slider 
    c[ImGuiCol_SliderGrab]            = kAccent;
    c[ImGuiCol_SliderGrabActive]      = kAccentHov;

    // Buttons 
    c[ImGuiCol_Button]                = { 0.14f, 0.16f, 0.22f, 1.00f };
    c[ImGuiCol_ButtonHovered]         = { kAccent.x, kAccent.y, kAccent.z, 0.80f };
    c[ImGuiCol_ButtonActive]          = kAccentAct;

    // Header 
    c[ImGuiCol_Header]                = { kAccent.x, kAccent.y, kAccent.z, 0.28f };
    c[ImGuiCol_HeaderHovered]         = { kAccent.x, kAccent.y, kAccent.z, 0.45f };
    c[ImGuiCol_HeaderActive]          = { kAccent.x, kAccent.y, kAccent.z, 0.65f };

    // Separator 
    c[ImGuiCol_Separator]             = kBorder;
    c[ImGuiCol_SeparatorHovered]      = { kAccent.x, kAccent.y, kAccent.z, 0.55f };
    c[ImGuiCol_SeparatorActive]       = kAccent;

    // Resize grip 
    c[ImGuiCol_ResizeGrip]            = { kAccent.x, kAccent.y, kAccent.z, 0.18f };
    c[ImGuiCol_ResizeGripHovered]     = { kAccent.x, kAccent.y, kAccent.z, 0.60f };
    c[ImGuiCol_ResizeGripActive]      = kAccent;

    // Tabs 
    c[ImGuiCol_Tab]                   = kBg1;
    c[ImGuiCol_TabHovered]            = { kAccent.x, kAccent.y, kAccent.z, 0.55f };
    c[ImGuiCol_TabActive]             = { 0.10f, 0.52f, 0.60f, 1.00f };
    c[ImGuiCol_TabUnfocused]          = { 0.06f, 0.07f, 0.10f, 1.00f };
    c[ImGuiCol_TabUnfocusedActive]    = kBg2;

    // Docking / Nav 
#ifdef IMGUI_HAS_DOCK
    c[ImGuiCol_DockingPreview]        = { kAccent.x, kAccent.y, kAccent.z, 0.55f };
    c[ImGuiCol_DockingEmptyBg]        = kBg0;
#endif
    c[ImGuiCol_NavHighlight]          = kAccent;
    c[ImGuiCol_NavWindowingHighlight] = { kAccent.x, kAccent.y, kAccent.z, 0.70f };
    c[ImGuiCol_NavWindowingDimBg]     = { 0.06f, 0.07f, 0.09f, 0.50f };
    c[ImGuiCol_ModalWindowDimBg]      = { 0.06f, 0.07f, 0.09f, 0.60f };

    // Plot 
    c[ImGuiCol_PlotLines]             = kAccent;
    c[ImGuiCol_PlotLinesHovered]      = kAccentHov;
    c[ImGuiCol_PlotHistogram]         = kAccent;
    c[ImGuiCol_PlotHistogramHovered]  = kAccentHov;

    // Misc 
    c[ImGuiCol_TextSelectedBg]        = { kAccent.x, kAccent.y, kAccent.z, 0.35f };
    c[ImGuiCol_DragDropTarget]        = kAccentHov;
    c[ImGuiCol_TableHeaderBg]         = { 0.10f, 0.11f, 0.16f, 1.00f };
    c[ImGuiCol_TableBorderStrong]     = { 0.20f, 0.23f, 0.32f, 1.00f };
    c[ImGuiCol_TableBorderLight]      = kBorder;
    c[ImGuiCol_TableRowBg]            = { 0.00f, 0.00f, 0.00f, 0.00f };
    c[ImGuiCol_TableRowBgAlt]         = { 1.00f, 1.00f, 1.00f, 0.03f };
}
