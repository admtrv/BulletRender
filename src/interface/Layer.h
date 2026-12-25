/*
 * Layer.h
 */

#pragma once

namespace BulletRender {
namespace interface {

// imgui lifetime
class ImGuiLayer {
public:
    explicit ImGuiLayer(bool docking = false);
    ~ImGuiLayer();

    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;

    void beginFrame();
    void endFrame();
};

} // namespace interface
} // namespace BulletRender
