#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <memory>

#include "Shader.h"
#include "BMDLoader.h"

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    bool Initialize();
    
    void UploadModel(BMDModel& model);
    void DrawModel(const BMDModel& model, const glm::mat4& projection, 
                   const glm::mat4& view, const glm::mat4& modelMatrix,
                   bool wireframe, int animIndex, int frame);
    void DrawGrid(const glm::mat4& projection, const glm::mat4& view, 
                  float size, int divisions);
    
    void SetModelTexture(GLuint textureID);

private:
    void CreateGridBuffers();
    void CreateShaders();

private:
    std::unique_ptr<Shader> m_ModelShader;
    std::unique_ptr<Shader> m_GridShader;
    
    GLuint m_GridVAO = 0;
    GLuint m_GridVBO = 0;
    int m_GridVertexCount = 0;
    
    GLuint m_CurrentTexture = 0;
    GLuint m_DefaultTexture = 0;
};
