#pragma once

#include "video_player.hpp"
#include "video_texture.hpp"

// ---------------------------------------------------------------------------
// draw_controls_bar
// Renders the bottom controls bar: Open / Play-Pause / Stop, seek slider,
// time label, volume, and the file-open dialog callback.
//
//   player       – the VideoPlayer to query / drive
//   tex          – VideoTexture updated when a new file is opened
//   win_w/win_h  – display size in pixels
//   controls_h   – height of the bar

void draw_controls_bar(VideoPlayer&  player,
                       VideoTexture& tex,
                       float win_w, float win_h, float controls_h);
