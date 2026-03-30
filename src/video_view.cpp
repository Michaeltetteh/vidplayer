#include "video_view.hpp"
#include "imgui/imgui.h"
#include <cstdio>

void draw_video_panel(const VideoTexture& tex,
                      float win_w, float win_h, float controls_h,
                      bool is_playing, double decoded_fps)
{
    const float avail_h = win_h - controls_h;

    if (tex.valid())
    {
        // Letter-box the video inside the available area
        const float vid_aspect = static_cast<float>(tex.width()) /
                                 static_cast<float>(tex.height());
        float box_w = win_w;
        float box_h = win_w / vid_aspect;
        if (box_h > avail_h) { box_h = avail_h; box_w = avail_h * vid_aspect; }
        const float off_x = (win_w  - box_w) * 0.5f;
        const float off_y = (avail_h - box_h) * 0.5f;

        ImGui::SetNextWindowPos (ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(win_w, avail_h));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
        ImGui::Begin("##VideoFrame", nullptr,
                     ImGuiWindowFlags_NoDecoration   |
                     ImGuiWindowFlags_NoInputs        |
                     ImGuiWindowFlags_NoFocusOnAppearing);

        ImGui::SetCursorPos(ImVec2(off_x, off_y));
        ImGui::Image(reinterpret_cast<ImTextureID>(
                         static_cast<uintptr_t>(tex.id())),
                     ImVec2(box_w, box_h));

        //FPS overlay
        if (is_playing)
        {
            char fps_buf[64];
            snprintf(fps_buf, sizeof(fps_buf), " %.1f fps ", decoded_fps);

            ImDrawList* dl  = ImGui::GetWindowDrawList();
            ImVec2 pad      = ImVec2(off_x + 8.0f, off_y + 8.0f);
            ImVec2 ts       = ImGui::CalcTextSize(fps_buf);
            ImVec2 bg_max   = ImVec2(pad.x + ts.x, pad.y + ts.y);

            dl->AddRectFilled(pad, bg_max, IM_COL32(0, 0, 0, 160), 4.0f);
            dl->AddText(pad, IM_COL32(0, 255, 80, 230), fps_buf);
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }
    else
    {
        //Splash / no-video placeholder
        ImGui::SetNextWindowPos (ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(win_w, avail_h));
        ImGui::Begin("##NoVideo", nullptr,
                     ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_NoFocusOnAppearing);

        ImGui::SetCursorPos(ImVec2(win_w * 0.5f - 120.0f,
                                   avail_h * 0.5f - 10.0f));
        ImGui::TextDisabled("Open a video file to start playback");

        ImGui::End();
    }
}
