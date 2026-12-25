/*
 * Window.cpp
 */

#include "Window.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>

// Windows: exported symbols pick the discrete GPU on hybrid systems
#ifdef _WIN32
extern "C" {
    __declspec(dllexport) unsigned long NvOptimusEnablement = 1;
    __declspec(dllexport) int           AmdPowerXpressRequestHighPerformance = 1;
}
#endif

namespace BulletRender {
namespace app {

// Linux: env hints PRIME offload / Mesa to use the discrete GPU
static void preferHighPerfGpuHint()
{
#ifdef __linux__
    setenv("__NV_PRIME_RENDER_OFFLOAD", "1", 0);
    setenv("__GLX_VENDOR_LIBRARY_NAME", "nvidia", 0);
    setenv("__VK_LAYER_NV_optimus",     "NVIDIA_only", 0);
    setenv("DRI_PRIME",                 "1", 0);
#endif
}

// too big window gets cut by system, aspect lost
static void fitToScreen(GLFWwindow* window, int width, int height)
{
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();

    if (!monitor)
    {
        return;
    }

    int areaX, areaY, areaWidth, areaHeight;
    glfwGetMonitorWorkarea(monitor, &areaX, &areaY, &areaWidth, &areaHeight);

    int left, top, right, bottom;
    glfwGetWindowFrameSize(window, &left, &top, &right, &bottom);

    const float scale = std::min(float(areaWidth - left - right) / float(width), float(areaHeight - top - bottom) / float(height));

    if (scale <= 0.0f || scale >= 1.0f)
    {
        return;
    }

    glfwSetWindowSize(window, int(float(width) * scale), int(float(height) * scale));
    glfwSetWindowPos(window, areaX + left, areaY + top);
}

GLFWwindow *Window::s_Window = nullptr;
std::string Window::s_title;
double Window::s_scrollAccum = 0.0;
bool Window::s_vsync = false;

void Window::scrollCallback(GLFWwindow*, double /*xoffset*/, double yoffset)
{
    s_scrollAccum += yoffset;
}

double Window::consumeScrollDelta()
{
    double v = s_scrollAccum;
    s_scrollAccum = 0.0;
    return v;
}

bool Window::init(const WindowConfig& cfg)
{
    if (cfg.preferHighPerfGpu)
    {
        preferHighPerfGpuHint();
    }

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, config::OpenGLMajor);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, config::OpenGLMinor);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SCALE_FRAMEBUFFER, cfg.highDpi ? GLFW_TRUE : GLFW_FALSE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);     // no core profile otherwise
#endif

    // resizable
    glfwWindowHint(GLFW_RESIZABLE, cfg.resizable ? GLFW_TRUE : GLFW_FALSE);

    // fullscreen keeps desktop mode
    GLFWmonitor* monitor = cfg.fullscreen ? glfwGetPrimaryMonitor() : nullptr;
    int width = cfg.width;
    int height = cfg.height;

    if (monitor)
    {
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);

        width = mode->width;
        height = mode->height;
    }

    s_Window = glfwCreateWindow(width, height, cfg.title.c_str(), monitor, nullptr);
    s_title = cfg.title;

    if (!s_Window)
    {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return false;
    }

    if (!monitor)
    {
        fitToScreen(s_Window, width, height);
    }

    glfwMakeContextCurrent(s_Window);

    glfwSetScrollCallback(s_Window, scrollCallback);

    setVSync(cfg.vsync);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD\n";
        return false;
    }

    int w, h; glfwGetFramebufferSize(s_Window, &w, &h);
    glViewport(0,0,w,h);


    return true;
}

void Window::shutdown()
{
    if (s_Window)
    {
        glfwDestroyWindow(s_Window);
        s_Window = nullptr;
    }

    glfwTerminate();
}

bool Window::shouldClose()
{
    return glfwWindowShouldClose(s_Window);
}

void Window::setShouldClose(bool value)
{
    glfwSetWindowShouldClose(s_Window, value ? GLFW_TRUE : GLFW_FALSE);
}

void Window::pollEvents()
{
    glfwPollEvents();
}
void Window::swapBuffers()
{
    glfwSwapBuffers(s_Window);
}

GLFWwindow *Window::get()
{
    return s_Window;
}

bool Window::isHovered()
{
    return glfwGetWindowAttrib(s_Window, GLFW_HOVERED) != 0;
}

bool Window::isKeyDown(utils::InputKey key)
{
    return glfwGetKey(s_Window, static_cast<int>(key)) == GLFW_PRESS;
}

bool Window::isMouseDown(utils::MouseButton button)
{
    int glfwButton = GLFW_MOUSE_BUTTON_LEFT;

    switch (button)
    {
        case utils::MouseButton::Right:  glfwButton = GLFW_MOUSE_BUTTON_RIGHT;  break;
        case utils::MouseButton::Middle: glfwButton = GLFW_MOUSE_BUTTON_MIDDLE; break;
        default: break;
    }

    return glfwGetMouseButton(s_Window, glfwButton) == GLFW_PRESS;
}

void Window::getCursorPos(double& x, double& y)
{
    glfwGetCursorPos(s_Window, &x, &y);
}

void Window::setCursorMode(CursorMode mode)
{
    const bool captured = mode == CursorMode::Captured;

    glfwSetInputMode(s_Window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

    // no desktop acceleration, captured only
    if (glfwRawMouseMotionSupported())
    {
        glfwSetInputMode(s_Window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
    }
}

CursorMode Window::getCursorMode()
{
    return glfwGetInputMode(s_Window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED
         ? CursorMode::Captured : CursorMode::Normal;
}

void Window::getSize(int& width, int& height)
{
    glfwGetFramebufferSize(s_Window, &width, &height);
}

void Window::setSize(int width, int height)
{
    glfwSetWindowSize(s_Window, width, height);
}

void Window::setTitle(const std::string& title)
{
    s_title = title;
    glfwSetWindowTitle(s_Window, s_title.c_str());
}

bool Window::isResizable()
{
    return glfwGetWindowAttrib(s_Window, GLFW_RESIZABLE) == GLFW_TRUE;
}

void Window::setResizable(bool resizable)
{
    glfwSetWindowAttrib(s_Window, GLFW_RESIZABLE, resizable ? GLFW_TRUE : GLFW_FALSE);
}

void Window::setVSync(bool enabled)
{
    s_vsync = enabled;
    glfwSwapInterval(enabled ? 1 : 0);
}

} // namespace app
} // namespace BulletRender