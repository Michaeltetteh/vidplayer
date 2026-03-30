#include "ui.hpp"
#include "theme.hpp"
#include "video_view.hpp"
#include "controls_bar.hpp"
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_glfw.h"
#include "imgui/backends/imgui_impl_opengl3.h"
#include "glad/glad.h"
#include <GLFW/glfw3.h>


Application::Application(const char* title, int width, int height)
    : m_window(title, width, height)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    apply_cinema_dark_theme();

    ImGui_ImplGlfw_InitForOpenGL(m_window.handle(), true);
    ImGui_ImplOpenGL3_Init(m_window.glsl_version());
    io.Fonts->AddFontDefault();

    m_shaders_2_load.push_back({"shaders/shader_vertx_1.glsl",
                                 "shaders/shader_frag_1.glsl"});
    load_shaders();

    m_player = std::make_unique<VideoPlayer>();
}

Application::~Application()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    // m_video_texture destroyed here (GL still valid; Window destroyed after)
    // m_window destroyed last (GLFW + GL context)
}


void Application::load_shaders()
{
    for (const auto& [vert, frag] : m_shaders_2_load)
        m_shaders.push_back(std::make_unique<Shader>(vert.c_str(), frag.c_str()));
}

void Application::start_frame()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Application::render()
{
    // Decode & upload new video frame when available
    if (m_player->is_open())
    {
        if (m_player->update())
            m_video_texture.upload(m_player->frame_data());
    }

    // UI panels
    ImGuiIO& io        = ImGui::GetIO();
    const float win_w  = io.DisplaySize.x;
    const float win_h  = io.DisplaySize.y;
    constexpr float CONTROLS_H = 70.0f;

    draw_video_panel(m_video_texture, win_w, win_h, CONTROLS_H,
                     m_player->is_playing(), m_player->decoded_fps());

    draw_controls_bar(*m_player, m_video_texture, win_w, win_h, CONTROLS_H);

    // Present
    ImGui::Render();
    int dw, dh;
    glfwGetFramebufferSize(m_window.handle(), &dw, &dh);
    glViewport(0, 0, dw, dh);
    glClearColor(m_clear_color.x, m_clear_color.y,
                 m_clear_color.z, m_clear_color.w);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    m_window.swap_buffers();
}


void Application::run()
{
    while (!m_window.should_close())
    {
        m_window.poll_events();
        start_frame();
        render();
    }
}
