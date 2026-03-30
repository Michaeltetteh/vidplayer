#pragma once

#include "imgui/imgui.h"
#include "window.hpp"
#include "video_texture.hpp"
#include "shader.hpp"
#include "video_player.hpp"
#include <memory>
#include <string>
#include <utility>
#include <vector>


class Application
{
public:
    Application(const char* title, int width, int height);
    ~Application();

    void run();

private:
    void load_shaders();
    void start_frame();
    void render();


    Window                                            m_window;        // destroyed last
    std::unique_ptr<VideoPlayer>                      m_player;
    VideoTexture                                      m_video_texture;
    ImVec4                                            m_clear_color{ 0.06f, 0.07f, 0.09f, 1.00f };

    std::vector<std::pair<std::string, std::string>>  m_shaders_2_load;
    std::vector<std::unique_ptr<Shader>>              m_shaders;
};
