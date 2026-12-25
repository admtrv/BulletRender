/*
 * Renderer.cpp
 */

#include "Renderer.h"
#include "render/ShaderLoader.h"

#include "utils/Debug.h"
#include "app/Window.h"

#include <glm/gtx/norm.hpp>

#include <algorithm>

namespace BulletRender {
namespace render {

std::vector<Renderer::Entry> Renderer::s_pre;
std::vector<Renderer::Entry> Renderer::s_overlay;
std::vector<Renderer::Entry> Renderer::s_post;
std::unique_ptr<FrameBuffer> Renderer::s_sceneFbo;
FrameBuffer* Renderer::s_target = nullptr;
unsigned Renderer::s_targetId = 0;
std::unique_ptr<DepthFrameBuffer> Renderer::s_dirShadowFbo;
std::vector<std::unique_ptr<DepthFrameBuffer>> Renderer::s_spotShadowFbos;
std::shared_ptr<GraphicsShader> Renderer::s_shadowShader;
std::shared_ptr<GraphicsShader> Renderer::s_defaultShader;
glm::vec4 Renderer::s_backgroundColor{colors::Background, 1.0f};
int Renderer::s_viewportWidth = 1;
int Renderer::s_viewportHeight = 1;

static constexpr int DIR_SHADOW_SIZE = 2048;
static constexpr int SPOT_SHADOW_SIZE = 1024;
static constexpr int MAX_SPOT_SHADOW_MAPS = 3;

// shader-side limits, must match counts in normal.frag.glsl
static constexpr int MAX_POINT_LIGHTS = 3;
static constexpr int MAX_SPOT_LIGHTS = 3;

// unit per material slot, shadow maps above
static constexpr unsigned DIFFUSE_UNIT = 0;
static constexpr unsigned SPECULAR_UNIT = 1;
static constexpr unsigned NORMAL_UNIT = 2;
static constexpr unsigned EMISSIVE_UNIT = 3;

// shadow map texture units, kept above any user-bound albedo
static constexpr unsigned DIR_SHADOW_UNIT = 8;
static constexpr unsigned SPOT_SHADOW_BASE_UNIT = 9; // 9, 10, 11 for 3 spots

// per-frame snapshot of scene lighting, bucketed by type
struct LightUniforms {
    glm::vec3 ambientColor{0.0f};

    bool hasDirectional = false;
    glm::vec3 dirDirection{0.0f, 1.0f, 0.0f};
    glm::vec3 dirColor{0.0f};
    bool dirCastsShadow = false;
    glm::mat4 dirLightVP{1.0f};
    const scene::DirectionalLight* dirLightPtr = nullptr;

    int pointCount = 0;
    glm::vec3 pointPos[MAX_POINT_LIGHTS]{};
    glm::vec3 pointColor[MAX_POINT_LIGHTS]{};
    float pointRange[MAX_POINT_LIGHTS]{};

    int spotCount = 0;
    glm::vec3 spotPos[MAX_SPOT_LIGHTS]{};
    glm::vec3 spotDir[MAX_SPOT_LIGHTS]{};
    glm::vec3 spotColor[MAX_SPOT_LIGHTS]{};
    float spotRange[MAX_SPOT_LIGHTS]{};
    float spotInnerCos[MAX_SPOT_LIGHTS]{};
    float spotOuterCos[MAX_SPOT_LIGHTS]{};
    int spotCastsShadow[MAX_SPOT_LIGHTS]{};
    glm::mat4 spotLightVP[MAX_SPOT_LIGHTS]{};
    const scene::SpotLight* spotLightPtrs[MAX_SPOT_LIGHTS]{};
};

static LightUniforms collectLights(const scene::Scene& scene)
{
    LightUniforms out;

    for (const std::shared_ptr<scene::Light>& light : scene.getLights())
    {
        if (!light || !light->isVisible()) continue;

        glm::vec3 weighted = light->getColor() * light->getIntensity();

        switch (light->getType())
        {
            case scene::LightType::Ambient:
            {
                out.ambientColor += weighted;
                break;
            }
            case scene::LightType::Directional:
            {
                // first directional only
                if (!out.hasDirectional)
                {
                    auto* d = static_cast<const scene::DirectionalLight*>(light.get());
                    out.hasDirectional = true;
                    out.dirDirection = d->getDirection();
                    out.dirColor = weighted;
                    out.dirCastsShadow = d->getCastsShadow();
                    if (out.dirCastsShadow)
                    {
                        out.dirLightVP = d->getViewProj();
                        out.dirLightPtr = d;
                    }
                }
                break;
            }
            case scene::LightType::Point:
            {
                if (out.pointCount < MAX_POINT_LIGHTS)
                {
                    auto* p = static_cast<const scene::PointLight*>(light.get());
                    int i = out.pointCount++;
                    out.pointPos[i] = p->getPosition();
                    out.pointColor[i] = weighted;
                    out.pointRange[i] = p->getRange();
                }
                break;
            }
            case scene::LightType::Spot:
            {
                if (out.spotCount < MAX_SPOT_LIGHTS)
                {
                    auto* s = static_cast<const scene::SpotLight*>(light.get());
                    int i = out.spotCount++;
                    out.spotPos[i] = s->getPosition();
                    out.spotDir[i] = s->getDirection();
                    out.spotColor[i] = weighted;
                    out.spotRange[i] = s->getRange();
                    out.spotInnerCos[i] = s->getInnerCos();
                    out.spotOuterCos[i] = s->getOuterCos();
                    bool cast = s->getCastsShadow();
                    out.spotCastsShadow[i] = cast ? 1 : 0;
                    if (cast)
                    {
                        out.spotLightVP[i] = s->getViewProj();
                        out.spotLightPtrs[i] = s;
                    }
                }
                break;
            }
        }
    }

    return out;
}

void Renderer::init()
{
    glEnable(GL_DEPTH_TEST);

    // create framebuffer with current window size
    int width, height;
    app::Window::getSize(width, height);
    s_sceneFbo = std::make_unique<FrameBuffer>(width, height, "Scene");

    // shadow resources
    s_dirShadowFbo = std::make_unique<DepthFrameBuffer>(DIR_SHADOW_SIZE, DIR_SHADOW_SIZE, "DirShadow");
    s_spotShadowFbos.clear();
    for (int i = 0; i < MAX_SPOT_SHADOW_MAPS; i++)
    {
        s_spotShadowFbos.emplace_back(std::make_unique<DepthFrameBuffer>(SPOT_SHADOW_SIZE, SPOT_SHADOW_SIZE, "SpotShadow" + std::to_string(i)));
    }
    s_shadowShader = ShaderLoader::load("shadow");

    std::cout << "GL vendor:   " << glGetString(GL_VENDOR)   << "\n";
    std::cout << "GL renderer: " << glGetString(GL_RENDERER) << "\n";
    std::cout << "GL version:  " << glGetString(GL_VERSION)  << "\n";
}

void Renderer::clear(float r, float g, float b, float a)
{
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::shutdown()
{
    s_pre.clear();
    s_overlay.clear();
    s_post.clear();

    s_sceneFbo.reset();

    s_dirShadowFbo.reset();
    s_spotShadowFbos.clear();
    s_shadowShader.reset();
    s_defaultShader.reset();
}

void Renderer::resizeViewport(int width, int height)
{
    s_viewportWidth = width;
    s_viewportHeight = height;

    glViewport(0, 0, width, height);

    if (s_sceneFbo)
    {
        s_sceneFbo->resize(width, height);
    }
}

glm::ivec2 Renderer::getViewport()
{
    // size from target, not window
    if (s_target)
    {
        return {s_target->getWidth(), s_target->getHeight()};
    }

    return {s_viewportWidth, s_viewportHeight};
}

float Renderer::getAspect()
{
    const glm::ivec2 viewport = getViewport();

    // minimized window has zero height
    return viewport.y > 0 ? float(viewport.x) / float(viewport.y) : 1.0f;
}

void Renderer::insert(std::vector<Entry>& passes, std::shared_ptr<IRenderPass> pass, int order)
{
    const auto place = std::find_if(passes.begin(), passes.end(), [order](const Entry& entry) { return entry.order > order; });

    passes.insert(place, Entry{std::move(pass), order});
}

void Renderer::registerPrePass(std::shared_ptr<IRenderPass> pass, int order)
{
    insert(s_pre, std::move(pass), order);
}

void Renderer::registerOverlayPass(std::shared_ptr<IRenderPass> pass, int order)
{
    insert(s_overlay, std::move(pass), order);
}

void Renderer::registerPostPass(std::shared_ptr<IRenderPass> pass, int order)
{
    insert(s_post, std::move(pass), order);
}

void Renderer::renderTo(const scene::Scene& scene, FrameBuffer& target)
{
    // must match target size
    if (s_sceneFbo)
    {
        s_sceneFbo->resize(target.getWidth(), target.getHeight());
    }

    s_target = &target;

    s_targetId = target.getId();
    target.bind();

    glViewport(0, 0, target.getWidth(), target.getHeight());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    render(scene);

    s_targetId = 0;
    target.unbind();

    s_target = nullptr;
}

void Renderer::render(const scene::Scene& scene)
{
    // ShadowPass first, fills depth maps for shadow-casting lights
    renderShadowPass(scene);

    // restore viewport after shadow pass
    int viewportW, viewportH;
    app::Window::getSize(viewportW, viewportH);
    glViewport(0, 0, viewportW, viewportH);

    // size from bound target
    if (s_target)
    {
        viewportW = s_target->getWidth();
        viewportH = s_target->getHeight();
        glViewport(0, 0, viewportW, viewportH);
    }

    // no post passes, straight to screen
    const bool hasActivePost = std::any_of(s_post.begin(), s_post.end(),
        [](const Entry& entry) { return entry.pass && entry.pass->isActive(); });

    bool useFramebuffer = hasActivePost && s_sceneFbo;

    if (useFramebuffer)
    {
        s_sceneFbo->bind();
    }

    // clear after shadow pass
    glClearColor(s_backgroundColor.r, s_backgroundColor.g, s_backgroundColor.b, s_backgroundColor.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // PrePass
    {
        const utils::DebugGroup group("Pre");

        for (const Entry& entry : s_pre)
        {
            if (entry.pass->isActive())
            {
                const utils::DebugGroup pass(entry.pass->getName());
                entry.pass->render(scene);
            }
        }
    }

    // BasePass
    {
        const utils::DebugGroup group("Base");
        renderBasePass(scene);
    }

    // unbind framebuffer
    if (useFramebuffer)
    {
        s_sceneFbo->unbind();

        // PostPass
        const utils::DebugGroup group("Post");

        for (const Entry& entry : s_post)
        {
            if (entry.pass->isActive())
            {
                const utils::DebugGroup pass(entry.pass->getName());
                entry.pass->render(scene);
            }
        }
    }

    // OverlayPass
    {
        const utils::DebugGroup group("Overlay");

        for (const Entry& entry : s_overlay)
        {
            if (entry.pass->isActive())
            {
                const utils::DebugGroup pass(entry.pass->getName());
                entry.pass->render(scene);
            }
        }
    }
}

static void renderSceneDepthOnly(const scene::Scene& scene, GraphicsShader& shadowShader, const glm::mat4& lightVP)
{
    shadowShader.bind();
    shadowShader.setMat4("uLightVP", lightVP);

    for (const auto& object : scene.getObjects())
    {
        if (!object || !object->isVisible()) continue;
        const scene::Model* model = object->getModel().get();
        if (!model) continue;

        const utils::DebugGroup draw(model->getName());

        shadowShader.setMat4("uModel", object->getTransform().getMatrix());

        for (const auto& mesh : model->getMeshes())
        {
            mesh.draw();
        }
    }
}

void Renderer::renderShadowPass(const scene::Scene& scene)
{
    if (!s_shadowShader) return;

    const utils::DebugGroup group("Shadow");

    LightUniforms snapshot = collectLights(scene);

    // directional
    if (snapshot.hasDirectional && snapshot.dirCastsShadow && s_dirShadowFbo)
    {
        const utils::DebugGroup light("Directional");

        s_dirShadowFbo->bind();
        glViewport(0, 0, s_dirShadowFbo->getWidth(), s_dirShadowFbo->getHeight());
        glClear(GL_DEPTH_BUFFER_BIT);

        // front culling reduces shadow acne
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);

        renderSceneDepthOnly(scene, *s_shadowShader, snapshot.dirLightVP);

        glCullFace(GL_BACK);
        glDisable(GL_CULL_FACE);

        s_dirShadowFbo->unbind();
    }

    // spots
    for (int i = 0; i < snapshot.spotCount && i < (int)s_spotShadowFbos.size(); i++)
    {
        if (!snapshot.spotCastsShadow[i]) continue;

        const utils::DebugGroup light("Spot" + std::to_string(i));

        auto& fbo = s_spotShadowFbos[i];
        fbo->bind();
        glViewport(0, 0, fbo->getWidth(), fbo->getHeight());
        glClear(GL_DEPTH_BUFFER_BIT);

        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);

        renderSceneDepthOnly(scene, *s_shadowShader, snapshot.spotLightVP[i]);

        glCullFace(GL_BACK);
        glDisable(GL_CULL_FACE);

        fbo->unbind();
    }
}

static GLenum toGl(TextureWrap wrap)
{
    switch (wrap)
    {
        case TextureWrap::Clamp:  return GL_CLAMP_TO_EDGE;
        case TextureWrap::Mirror: return GL_MIRRORED_REPEAT;
        default:                  return GL_REPEAT;
    }
}

// no mipmaps for nearest
static void applySampler(Texture2D& texture, const Sampler& sampler)
{
    const bool pixel = sampler.filter == TextureFilter::Pixel;

    GLenum min = pixel ? GL_NEAREST : GL_LINEAR;

    if (texture.hasMipmaps())
    {
        min = pixel ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR;
    }

    texture.setFilter(min, pixel ? GL_NEAREST : GL_LINEAR);
    texture.setWrap(toGl(sampler.wrapU), toGl(sampler.wrapV));
}

struct SlotUniforms {
    const char* sampler;
    const char* has;
    const char* offset;
    const char* scale;
    const char* flip;
    unsigned unit;
};

constexpr SlotUniforms DIFFUSE_SLOT{"uDiffuseMap", "uHasDiffuseMap", "uDiffuseOffset", "uDiffuseScale", "uDiffuseFlip", DIFFUSE_UNIT};
constexpr SlotUniforms SPECULAR_SLOT{"uSpecularMap", "uHasSpecularMap", "uSpecularOffset", "uSpecularScale", "uSpecularFlip", SPECULAR_UNIT};
constexpr SlotUniforms NORMAL_SLOT{"uNormalMap", "uHasNormalMap", "uNormalOffset", "uNormalScale", "uNormalFlip", NORMAL_UNIT};
constexpr SlotUniforms EMISSIVE_SLOT{"uEmissiveMap", "uHasEmissiveMap", "uEmissiveOffset", "uEmissiveScale", "uEmissiveFlip", EMISSIVE_UNIT};

// empty slot, plain color fallback
static void bindSlot(GraphicsShader& shader, const TextureSlot& slot, const SlotUniforms& uniforms)
{
    shader.setInt(uniforms.has, slot.empty() ? 0 : 1);

    if (slot.empty())
    {
        return;
    }

    slot.texture->bind(uniforms.unit);
    applySampler(*slot.texture, slot.sampler);

    shader.setInt(uniforms.sampler, int(uniforms.unit));
    shader.setVec2(uniforms.offset, slot.uvOffset);
    shader.setVec2(uniforms.scale, slot.uvScale);
    shader.setVec2(uniforms.flip, {slot.sampler.flipU ? 1.0f : 0.0f, slot.sampler.flipV ? 1.0f : 0.0f});
}

static void applyLights(GraphicsShader& shader, const LightUniforms& lights)
{
    shader.setVec3("uAmbientColor", lights.ambientColor);

    shader.setInt("uHasDirLight", lights.hasDirectional ? 1 : 0);
    shader.setVec3("uDirLightDir", lights.dirDirection);
    shader.setVec3("uDirLightColor", lights.dirColor);
    shader.setInt("uDirCastsShadow", lights.dirCastsShadow ? 1 : 0);
    shader.setMat4("uDirLightVP", lights.dirLightVP);

    shader.setInt("uPointCount", lights.pointCount);
    for (int i = 0; i < lights.pointCount; i++)
    {
        std::string base = "uPointLights[" + std::to_string(i) + "].";
        shader.setVec3((base + "position").c_str(), lights.pointPos[i]);
        shader.setVec3((base + "color").c_str(), lights.pointColor[i]);
        shader.setFloat((base + "range").c_str(), lights.pointRange[i]);
    }

    shader.setInt("uSpotCount", lights.spotCount);
    for (int i = 0; i < lights.spotCount; i++)
    {
        std::string base = "uSpotLights[" + std::to_string(i) + "].";
        shader.setVec3((base + "position").c_str(), lights.spotPos[i]);
        shader.setVec3((base + "direction").c_str(), lights.spotDir[i]);
        shader.setVec3((base + "color").c_str(), lights.spotColor[i]);
        shader.setFloat((base + "range").c_str(), lights.spotRange[i]);
        shader.setFloat((base + "innerCos").c_str(), lights.spotInnerCos[i]);
        shader.setFloat((base + "outerCos").c_str(), lights.spotOuterCos[i]);

        std::string vpName = "uSpotLightVP[" + std::to_string(i) + "]";
        shader.setMat4(vpName.c_str(), lights.spotLightVP[i]);

        std::string csName = "uSpotCastsShadow[" + std::to_string(i) + "]";
        shader.setInt(csName.c_str(), lights.spotCastsShadow[i]);
    }
}

void Renderer::bindShadowMaps(GraphicsShader& shader)
{
    // directional shadow map on fixed texture unit
    if (s_dirShadowFbo)
    {
        glActiveTexture(GL_TEXTURE0 + DIR_SHADOW_UNIT);
        glBindTexture(GL_TEXTURE_2D, s_dirShadowFbo->getDepthTexture());
        shader.setInt("uDirShadowMap", (int)DIR_SHADOW_UNIT);
    }

    // spot shadow maps on consecutive units
    for (int i = 0; i < (int)s_spotShadowFbos.size(); i++)
    {
        glActiveTexture(GL_TEXTURE0 + SPOT_SHADOW_BASE_UNIT + i);
        glBindTexture(GL_TEXTURE_2D, s_spotShadowFbos[i]->getDepthTexture());

        std::string name = "uSpotShadowMap[" + std::to_string(i) + "]";
        shader.setInt(name.c_str(), (int)(SPOT_SHADOW_BASE_UNIT + i));
    }
}

void Renderer::renderBasePass(const scene::Scene& scene)
{
    const scene::Camera* cam = scene.getActiveCamera();
    if (!cam)
    {
        std::cerr << "renderer: no camera set in scene\n";
        return;
    }

    // reset depth state after pre passes
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    LightUniforms lights = collectLights(scene);

    // solid first, blended back to front
    std::vector<const scene::SceneObject*> queue;

    for (const auto& object : scene.getObjects())
    {
        if (object && object->isVisible() && object->getModel())
        {
            queue.push_back(object.get());
        }
    }

    const glm::vec3 eye = cam->getPosition();

    // distance to origin
    const auto distance = [&eye](const scene::SceneObject* object) {
        return glm::distance2(eye, glm::vec3(object->getTransform().getMatrix()[3]));
    };

    std::stable_sort(queue.begin(), queue.end(), [&distance](const scene::SceneObject* left, const scene::SceneObject* right) {
        const bool leftBlends = left->getMaterial().isBlended();
        const bool rightBlends = right->getMaterial().isBlended();

        if (leftBlends != rightBlends)
        {
            return !leftBlends;
        }

        return leftBlends && distance(left) > distance(right);
    });

    bool blending = false;

    for (const scene::SceneObject* object : queue)
    {
        const utils::DebugGroup draw(object->getModel()->getName());

        // blended still write depth for later passes
        if (!blending && object->getMaterial().isBlended())
        {
            blending = true;

            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }

        const Material& material = object->getMaterial();
        const std::shared_ptr<GraphicsShader> shader = material.shader ? material.shader : s_defaultShader;

        if (!shader)
        {
            continue;
        }

        if (material.doubleSided)
        {
            glDisable(GL_CULL_FACE);
        }
        else
        {
            glEnable(GL_CULL_FACE);
        }

        shader->bind();
        shader->setMat4("uView", cam->getView());
        shader->setMat4("uProj", cam->getProj(Renderer::getAspect()));
        shader->setMat4("uModel", object->getTransform().getMatrix());
        shader->setMat3("uNormalMatrix", object->getTransform().getNormalMatrix());
        shader->setVec3("uCameraPos", cam->getPosition());

        applyLights(*shader, lights);
        bindShadowMaps(*shader);

        shader->setVec3("uDiffuse", material.diffuse);
        shader->setVec3("uSpecular", material.specular);
        shader->setFloat("uShininess", material.shininess);
        shader->setVec3("uEmissive", material.emissive);

        shader->setVec2("uFrameScale", object->getFrameScale());
        shader->setVec2("uFrameOffset", object->getFrameOffset());

        shader->setInt("uUnlit", material.shading == Shading::Unlit ? 1 : 0);
        shader->setInt("uAlphaMask", material.alphaMode == AlphaMode::Mask ? 1 : 0);
        shader->setFloat("uAlphaCutoff", material.alphaCutoff);

        bindSlot(*shader, material.diffuseTexture, DIFFUSE_SLOT);
        bindSlot(*shader, material.specularTexture, SPECULAR_SLOT);
        bindSlot(*shader, material.normalTexture, NORMAL_SLOT);
        bindSlot(*shader, material.emissiveTexture, EMISSIVE_SLOT);

        for (const scene::Mesh& mesh : object->getModel()->getMeshes())
        {
            mesh.draw();
        }
    }

    // restore culling
    glEnable(GL_CULL_FACE);

    // restore blending
    if (blending)
    {
        glDisable(GL_BLEND);
    }
}

} // namespace render
} // namespace BulletRender