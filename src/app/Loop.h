/*
 * Loop.h
 */

#pragma once

#include "Config.h"
#include "Window.h"
#include "render/Renderer.h"
#include "scene/Scene.h"
#include "utils/Time.h"

#include <functional>
#include <glm/glm.hpp>

namespace BulletRender {
namespace app {

class Loop {
public:
    explicit Loop(scene::Scene& scene);

    void run(const std::function<void(float)>& update);

    // hooks
    void setBeforeFrame(std::function<void()> callback) { m_beforeFrame = std::move(callback); }
    void setAfterFrame(std::function<void()> callback) { m_afterFrame = std::move(callback); }
    void setFrameHooks(std::function<void()> begin, std::function<void()> end) { m_beginFrame = std::move(begin); m_endFrame = std::move(end); }

    // off if caller draws into own targets
    static void setDrawScene(bool enabled) { s_drawScene = enabled; }

    // zero = unlimited
    static void setFrameRateLimit(int fps) { s_frameRateLimit = fps; }
    static int getFrameRateLimit() { return s_frameRateLimit; }

private:
    static void waitForFrameLimit(double frameStart);

    scene::Scene& m_scene;
    std::function<void()> m_beforeFrame;
    std::function<void()> m_afterFrame;
    std::function<void()> m_beginFrame;
    std::function<void()> m_endFrame;
    static int s_frameRateLimit;
    static bool s_drawScene;
};

} // namespace app
} // namespace BulletRender
