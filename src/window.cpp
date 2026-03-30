#include "window.hpp"
#include "imgui/imgui.h"
#include <cstdio>

// Static GLFW callbacks (forward-declared)
static void glfw_error_callback(int error, const char* description);
static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
static void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos);
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);


Window::Window(const char* title, int width, int height)
    : m_width(width), m_height(height)
{
    if (!init(title))
        printf("Window: initialisation failed\n");
}

Window::~Window()
{
    if (m_handle)
        glfwDestroyWindow(m_handle);
    glfwTerminate();
}

bool Window::init(const char* title)
{
    glfwSetErrorCallback(glfw_error_callback);

    if (!glfwInit())
    {
        printf("Window: failed to initialise GLFW\n");
        return false;
    }

    // Select GL / GLSL version
#if defined(IMGUI_IMPL_OPENGL_ES2)
    m_glsl_version = "#version 100";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
#elif defined(__APPLE__)
    printf("Window: GL 3.2 / GLSL 150\n");
    m_glsl_version = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#else
    m_glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif

    m_handle = glfwCreateWindow(m_width, m_height, title, nullptr, nullptr);
    if (!m_handle)
    {
        printf("Window: failed to create GLFW window\n");
        return false;
    }

    glfwMakeContextCurrent(m_handle);
    glfwSwapInterval(1); // vsync

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        printf("Window: failed to initialise GLAD\n");
        return false;
    }

    glfwSetMouseButtonCallback(m_handle, &mouse_button_callback);
    glfwSetCursorPosCallback  (m_handle, &cursor_pos_callback);
    glfwSetKeyCallback        (m_handle, &key_callback);

    return true;
}

bool Window::should_close() const
{
    return glfwWindowShouldClose(m_handle);
}

void Window::poll_events()
{
    glfwPollEvents();
}

void Window::swap_buffers()
{
    glfwSwapBuffers(m_handle);
}

// Callbacks
static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

static void mouse_button_callback(GLFWwindow* /*window*/, int /*button*/,
                                   int /*action*/, int /*mods*/)
{
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
}

static void cursor_pos_callback(GLFWwindow* /*window*/,
                                 double /*xpos*/, double /*ypos*/)
{
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
}

static void key_callback(GLFWwindow* window, int key, int /*scancode*/,
                          int action, int /*mods*/)
{
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureKeyboard) return;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}
