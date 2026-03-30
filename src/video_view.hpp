#pragma once

#include "video_texture.hpp"

// draw_video_panel
// Renders the full-viewport video display ImGui window.
//   tex          – the video texture to display (may be invalid → splash shown)
//   win_w/win_h  – display size in pixels
//   controls_h   – height reserved for the controls bar at the bottom
//   is_playing   – whether playback is active (drives FPS overlay visibility)
//   decoded_fps  – runtime-measured frames-per-second

void draw_video_panel(const VideoTexture& tex,
                      float win_w, float win_h, float controls_h,
                      bool is_playing, double decoded_fps);
