/*
 * Loop.cpp
 */

#include "Loop.h"

#include <chrono>
#include <thread>

namespace BulletRender {
namespace app {

int Loop::s_frameRateLimit = 0;
bool Loop::s_drawScene = true;

void Loop::waitForFrameLimit(double frameStart)
{
    // vsync already paces swap
    if (s_frameRateLimit <= 0 || Window::isVSync())
    {
        return;
    }

    const double target = 1.0 / static_cast<double>(s_frameRateLimit);
    const double remaining = target - (utils::timeSeconds() - frameStart);

    if (remaining > 0.0)
    {
        std::this_thread::sleep_for(std::chrono::duration<double, std::ratio<1>>(remaining));
    }
}

Loop::Loop(scene::Scene& scene) : m_scene(scene) {}

void Loop::run(const std::function<void(float)>& update)
{
    utils::FrameTimer timer;

    while (!Window::shouldClose())
    {
        const double frameStart = utils::timeSeconds();
        float dt = timer.tick();

        Window::pollEvents();

        if (m_beforeFrame)
        {
            m_beforeFrame();
        }

        if (m_beginFrame)
        {
            m_beginFrame();
        }

        if (update)
        {
            update(dt);
        }

        int fbw;
        int fbh;
        Window::getSize(fbw, fbh);
        render::Renderer::resizeViewport(fbw, fbh);

        const glm::vec4& clearColor = render::Renderer::getBackgroundColor();
        render::Renderer::clear(clearColor.r, clearColor.g, clearColor.b, clearColor.a);

        if (s_drawScene)
        {
            render::Renderer::render(m_scene);
        }

        if (m_endFrame)
        {
            m_endFrame();
        }

        Window::swapBuffers();

        if (m_afterFrame)
        {
            m_afterFrame();
        }

        waitForFrameLimit(frameStart);
    }
}

} // namespace app
} // namespace BulletRender
