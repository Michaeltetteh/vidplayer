#pragma once

#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <string>


class Window
{
public:
    Window(const char* title, int width, int height);
    ~Window();

    // Non-copyable
    Window(const Window&)            = delete;
    Window& operator=(const Window&) = delete;

    bool        should_close()  const;
    void        poll_events();
    void        swap_buffers();

    GLFWwindow* handle()        const { return m_handle; }
    const char* glsl_version()  const { return m_glsl_version; }
    int         width()         const { return m_width; }
    int         height()        const { return m_height; }

private:
    bool init(const char* title);

    GLFWwindow* m_handle       = nullptr;
    const char* m_glsl_version = nullptr;
    int         m_width;
    int         m_height;
};
