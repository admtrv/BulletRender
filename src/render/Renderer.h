/*
 * Renderer.h
 */

#pragma once

#include "Colors.h"
#include "Shader.h"
#include "buffers/FrameBuffer.h"
#include "buffers/DepthFrameBuffer.h"
#include "scene/models/Model.h"
#include "scene/models/Mesh.h"
#include "scene/Scene.h"
#include "scene/Camera.h"
#include "scene/Light.h"
#include "passes/RenderPass.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>

#include <algorithm>
#include <string>
#include <memory>
#include <iostream>

namespace BulletRender {
namespace render {

// fwd
class Model;
class Shader;
class IRenderPass;
class FrameBuffer;

class Renderer {
public:
    static void init();
    static void clear(float r, float g, float b, float a);
    static void render(const scene::Scene& scene);
    static void renderTo(const scene::Scene& scene, FrameBuffer& target);   // same frame into texture
    static void resizeViewport(int width, int height);
    static void shutdown();     // before gl context dies

    // lower order first
    static void registerPrePass(std::shared_ptr<IRenderPass> pass, int order = 0);
    static void registerOverlayPass(std::shared_ptr<IRenderPass> pass, int order = 0);     // over final image
    static void registerPostPass(std::shared_ptr<IRenderPass> pass, int order = 0);

    static FrameBuffer* getSceneFrameBuffer() { return s_sceneFbo.get(); }

    static unsigned getTarget() { return s_targetId; }

    static const glm::vec4& getBackgroundColor() { return s_backgroundColor; }
    static void setBackgroundColor(const glm::vec4& color) { s_backgroundColor = color; }

    // fallback for objects without shader
    static void setDefaultShader(std::shared_ptr<GraphicsShader> shader) { s_defaultShader = std::move(shader); }

    static float getAspect();

    // pixels
    static glm::ivec2 getViewport();

private:
    static void renderBasePass(const scene::Scene& scene);
    static void renderShadowPass(const scene::Scene& scene);
    static void bindShadowMaps(GraphicsShader& shader);

    struct Entry {
        std::shared_ptr<IRenderPass> pass;
        int order = 0;
    };

    static void insert(std::vector<Entry>& passes, std::shared_ptr<IRenderPass> pass, int order);

    static std::vector<Entry> s_pre;
    static std::vector<Entry> s_overlay;
    static std::vector<Entry> s_post;

    static std::unique_ptr<FrameBuffer> s_sceneFbo;
    static std::unique_ptr<DepthFrameBuffer> s_dirShadowFbo;
    static std::vector<std::unique_ptr<DepthFrameBuffer>> s_spotShadowFbos;
    static std::shared_ptr<GraphicsShader> s_shadowShader;
    static std::shared_ptr<GraphicsShader> s_defaultShader;

    static FrameBuffer* s_target;
    static unsigned s_targetId;     // zero = window

    static glm::vec4 s_backgroundColor;

    static int s_viewportWidth;
    static int s_viewportHeight;
};


} // namespace render
} // namespace BulletRender