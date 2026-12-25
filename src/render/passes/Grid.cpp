/*
 * Grid.cpp
 */

#include "Grid.h"
#include "render/ShaderLoader.h"

#include "render/Renderer.h"

#include <glm/gtc/matrix_inverse.hpp>
#include <glad/glad.h>

namespace BulletRender {
namespace render {

Grid::Grid(bool enabled) {
    m_enabled = enabled;

    m_prog = ShaderLoader::load("grid");
    glGenVertexArrays(1, &m_Vao);
}

Grid::~Grid() {
    if (m_Vao)
    {
        glDeleteVertexArrays(1, &m_Vao);
    }
}

void Grid::render(const scene::Scene& scene)
{
    if (!m_prog)
    {
        return;
    }

    const scene::Camera* cam = scene.getActiveCamera();

    if (!cam )
    {
        std::cerr << "grid: no camera in scene\n";
        return;
    }

    glm::mat4 view = cam->getView();
    glm::mat4 proj = cam->getProj(Renderer::getAspect());

    // depth
    GLboolean depthEnabled = glIsEnabled(GL_DEPTH_TEST);
    if (!depthEnabled)
    {
        glEnable(GL_DEPTH_TEST);
    }
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

    GLboolean blendEnabled = glIsEnabled(GL_BLEND);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_prog->bind();
    m_prog->setMat4("uInvViewProj", glm::inverse(proj * view));
    m_prog->setMat4("uViewProj", proj * view);
    m_prog->setFloat("uNear", cam->getNear());
    m_prog->setFloat("uFar", cam->getFar());

    m_prog->setVec3("uCameraPos", cam->getPosition());
    m_prog->setFloat("uFadeStart", cam->getFar() * m_fadeStart);
    m_prog->setFloat("uFadeEnd", cam->getFar() * m_fadeEnd);

    glBindVertexArray(m_Vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    if (!blendEnabled)
    {
        glDisable(GL_BLEND);
    }

    if (!depthEnabled)
    {
        glDisable(GL_DEPTH_TEST);
    }
}

} // namespace render
} // namespace BulletRender
