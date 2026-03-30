#include "controls_bar.hpp"
#include "../lib/ImGuiFileDialog/ImGuiFileDialog.h"
#include "imgui/imgui.h"
#include <cstdio>
#include <string>


static std::string format_time(double secs)
{
    if (secs < 0) secs = 0;
    int total = static_cast<int>(secs);
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;
    char buf[32];
    if (h > 0) snprintf(buf, sizeof(buf), "%d:%02d:%02d", h, m, s);
    else        snprintf(buf, sizeof(buf), "%d:%02d",      m, s);
    return buf;
}

void draw_controls_bar(VideoPlayer&  player,
                       VideoTexture& tex,
                       float win_w, float win_h, float controls_h)
{
    ImGui::SetNextWindowPos (ImVec2(0.0f, win_h - controls_h));
    ImGui::SetNextWindowSize(ImVec2(win_w, controls_h));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.06f, 0.06f, 0.06f, 0.95f));
    ImGui::Begin("##Controls", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::PopStyleColor();

    // Open 
    if (ImGui::Button("Open"))
    {
        IGFD::FileDialogConfig cfg; cfg.path = ".";
        ImGuiFileDialog::Instance()->OpenDialog(
            "ChooseVideo", "Choose Video File",
            ".mp4,.mov,.avi,.mkv,.webm,.flv,.ts,.m4v", cfg);
    }

    // Play / Pause
    ImGui::SameLine();
    const bool has_video = player.is_open();
    if (!has_video) ImGui::BeginDisabled();

    const char* pp_label = (has_video && player.is_playing()) ? "Pause" : "Play ";
    if (ImGui::Button(pp_label) && has_video)
    {
        if (player.is_playing())
            player.pause();
        else
        {
            if (player.is_eof()) player.seek(0.0);
            player.play();
        }
    }

    // Stop 
    ImGui::SameLine();
    if (ImGui::Button("Stop") && has_video)
    {
        player.pause();
        player.seek(0.0);
    }

    if (!has_video) ImGui::EndDisabled();

    //Seek slider
    ImGui::SameLine();
    double duration = has_video ? player.duration()     : 1.0;
    double cur_time = has_video ? player.current_time() : 0.0;
    float  seek_val = static_cast<float>(duration > 0.0 ? cur_time / duration : 0.0);

    ImGui::SetNextItemWidth(win_w - 346.0f);
    if (ImGui::SliderFloat("##seek", &seek_val, 0.0f, 1.0f, "") && has_video)
    {
        const bool was_playing = player.is_playing();
        player.seek(seek_val * duration);
        tex.upload(player.frame_data()); // show seeked frame immediately
        if (was_playing) player.play();
    }

    // Time
    ImGui::SameLine();
    std::string time_str = format_time(cur_time) + " / " + format_time(duration);
    ImGui::TextUnformatted(time_str.c_str());

    // Volumes
    if (has_video && player.has_audio())
    {
        ImGui::SameLine();
        ImGui::TextUnformatted(" Vol");
        ImGui::SameLine();
        float vol = player.volume();
        ImGui::SetNextItemWidth(80.0f);
        if (ImGui::SliderFloat("##vol", &vol, 0.0f, 1.0f, ""))
            player.set_volume(vol);
    }

    ImGui::End();

    // dialog callback 
    if (ImGuiFileDialog::Instance()->Display("ChooseVideo"))
    {
        if (ImGuiFileDialog::Instance()->IsOk())
        {
            std::string path = ImGuiFileDialog::Instance()->GetFilePathName();
            player.close();
            if (player.open(path))
            {
                tex.allocate(player.frame_width(), player.frame_height());
                tex.upload(player.frame_data());
                player.play();
            }
            else
            {
                printf("Failed to open: %s\n", path.c_str());
            }
        }
        ImGuiFileDialog::Instance()->Close();
    }
}
