/**
 * @file SkyboxRenderer.cpp
 * @brief Implementation of SkyboxRenderer
 */

#include "SkyboxRenderer.h"
#include "ofGraphics.h"
#include "ofLog.h"
#include <GL/glew.h>

namespace render {

bool SkyboxRenderer::setup(std::shared_ptr<Cubemap> cubemap) {
  cubemap_ = cubemap;

  if (!cubemap_ || !cubemap_->isAllocated()) {
    ofLogError("SkyboxRenderer") << "Invalid cubemap";
    return false;
  }

  // Load skybox shader
  if (!loadShader()) {
    ofLogError("SkyboxRenderer") << "Failed to load skybox shader";
    return false;
  }

  // Create skybox mesh
  createSkyboxMesh();

  ofLogNotice("SkyboxRenderer") << "✅ Skybox renderer initialized";
  return true;
}

void SkyboxRenderer::draw(const glm::mat4& viewMatrix, const glm::mat4& projectionMatrix) {
  if (!isReady()) {
    return;
  }

  // Save OpenGL state
  ofPushStyle();
  GLboolean depthMask;
  glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
  
  GLenum depthFunc;
  glGetIntegerv(GL_DEPTH_FUNC, (GLint*)&depthFunc);

  // ✅ FIX: Change depth function to LEQUAL (allows z=1.0 to pass)
  glDepthFunc(GL_LEQUAL);
  
  // Disable depth writing (skybox is always behind everything)
  glDepthMask(GL_FALSE);

  // Remove translation from view matrix (keep rotation only)
  glm::mat4 viewRotation = glm::mat4(glm::mat3(viewMatrix));

  // Bind shader
  shader_.begin();
  shader_.setUniformMatrix4f("view", viewRotation);
  shader_.setUniformMatrix4f("projection", projectionMatrix);
  shader_.setUniform1f("brightness", brightness_);
  shader_.setUniform1i("skybox", 0); // Texture unit 0

  // Bind cubemap
  glActiveTexture(GL_TEXTURE0);
  cubemap_->bind();

  // Draw skybox cube
  skyboxVbo_.draw(GL_TRIANGLES, 0, 36);

  // Unbind
  cubemap_->unbind();
  shader_.end();

  // Restore OpenGL state
  glDepthFunc(depthFunc);
  glDepthMask(depthMask);
  ofPopStyle();
}

// === Private methods ===

void SkyboxRenderer::createSkyboxMesh() {
  // Skybox cube vertices (36 vertices for 6 faces, 2 triangles each)
  std::vector<glm::vec3> vertices = {
      // Back face
      {-1.0f, -1.0f, -1.0f}, {-1.0f, 1.0f, -1.0f}, {1.0f, 1.0f, -1.0f},
      {1.0f, 1.0f, -1.0f}, {1.0f, -1.0f, -1.0f}, {-1.0f, -1.0f, -1.0f},
      // Front face
      {-1.0f, -1.0f, 1.0f}, {1.0f, -1.0f, 1.0f}, {1.0f, 1.0f, 1.0f},
      {1.0f, 1.0f, 1.0f}, {-1.0f, 1.0f, 1.0f}, {-1.0f, -1.0f, 1.0f},
      // Left face
      {-1.0f, 1.0f, 1.0f}, {-1.0f, 1.0f, -1.0f}, {-1.0f, -1.0f, -1.0f},
      {-1.0f, -1.0f, -1.0f}, {-1.0f, -1.0f, 1.0f}, {-1.0f, 1.0f, 1.0f},
      // Right face
      {1.0f, 1.0f, 1.0f}, {1.0f, -1.0f, 1.0f}, {1.0f, -1.0f, -1.0f},
      {1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, -1.0f}, {1.0f, 1.0f, 1.0f},
      // Bottom face
      {-1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, 1.0f},
      {1.0f, -1.0f, 1.0f}, {-1.0f, -1.0f, 1.0f}, {-1.0f, -1.0f, -1.0f},
      // Top face
      {-1.0f, 1.0f, -1.0f}, {-1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f},
      {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, -1.0f}, {-1.0f, 1.0f, -1.0f}
  };

  // Upload to VBO using OpenFrameworks API
  skyboxVbo_.setVertexData(&vertices[0], vertices.size(), GL_STATIC_DRAW);
}

bool SkyboxRenderer::loadShader() {
  // Inline simple skybox shader (can be moved to external files later)
  std::string vertexShader = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;

    out vec3 TexCoords;

    uniform mat4 view;
    uniform mat4 projection;

    void main() {
        TexCoords = aPos;
        vec4 pos = projection * view * vec4(aPos, 1.0);
        gl_Position = pos.xyww; // Trick: set z=w to ensure skybox is always at far plane
    }
  )";

  std::string fragmentShader = R"(
    #version 330 core
    in vec3 TexCoords;
    out vec4 FragColor;

    uniform samplerCube skybox;
    uniform float brightness;

    void main() {
        vec3 color = texture(skybox, TexCoords).rgb;
        FragColor = vec4(color * brightness, 1.0);
    }
  )";

  // Load from strings
  bool success = shader_.setupShaderFromSource(GL_VERTEX_SHADER, vertexShader);
  success = success && shader_.setupShaderFromSource(GL_FRAGMENT_SHADER, fragmentShader);
  success = success && shader_.linkProgram();

  if (!success) {
    ofLogError("SkyboxRenderer") << "Shader compilation failed";
    return false;
  }

  ofLogNotice("SkyboxRenderer") << "✅ Skybox shader compiled";
  return true;
}

} // namespace render
