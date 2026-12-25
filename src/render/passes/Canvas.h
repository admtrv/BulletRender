/*
 * Canvas.h
 */

#pragma once

#include "RenderPass.h"
#include "render/Shader.h"
#include "render/text/Font.h"
#include "render/textures/Texture2D.h"

#include <glm/glm.hpp>
#include <glad/glad.h>

#include <memory>
#include <string>
#include <vector>

namespace BulletRender {
namespace render {


struct CanvasVertex {
    glm::vec2 pos;
    glm::vec2 uv;
    glm::vec4 color;
    float coverage = 0.0f;     // alpha in red channel, glyphs only
};

// 2d layer over frame, pixels
//
//   (0,0)              (w,0)
//     +------------------+
//     |                  |
//     +------------------+
//   (0,h)              (w,h)

class Canvas final : public IRenderPass {
public:
    Canvas();
    ~Canvas();

    // frame
    void addRect(const glm::vec2& position, const glm::vec2& size, const glm::vec4& color);
    void addImage(const Texture* texture, const glm::vec2& position, const glm::vec2& size, const glm::vec4& tint = glm::vec4(1.0f));

    // position = left end of baseline
    void addText(Font& font, const std::string& text, const glm::vec2& position, float size, const glm::vec4& color);
    static glm::vec2 measureText(Font& font, const std::string& text, float size);

    void render(const scene::Scene& scene) override;
    const char* getName() const override { return "Canvas"; }

    void endFrame();

private:
    struct Batch {
        const Texture* texture = nullptr;
        size_t count = 0;               // vertices, six per quad
    };

    void addQuad(const Texture* texture, const glm::vec2& position, const glm::vec2& size, const glm::vec2& uvMin, const glm::vec2& uvMax, const glm::vec4& color, bool coverage = false);

    std::shared_ptr<GraphicsShader> m_program;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;

    // for plain color
    std::unique_ptr<Texture2D> m_blank;

    std::vector<CanvasVertex> m_vertices;
    std::vector<Batch> m_batches;
};

} // namespace render
} // namespace BulletRender
