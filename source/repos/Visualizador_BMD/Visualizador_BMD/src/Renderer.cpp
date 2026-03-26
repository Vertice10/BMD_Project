#include "Renderer.h"
#include "Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>

// Embedded shaders
static const char* MODEL_VERTEX_SHADER = R"(
#version 450 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in ivec4 aBoneIndices;
layout(location = 4) in vec4 aBoneWeights;

out vec3 vNormal;
out vec2 vTexCoord;
out vec3 vFragPos;

uniform mat4 uProjection;
uniform mat4 uView;
uniform mat4 uModel;

void main() {
    vec4 worldPos = uModel * vec4(aPosition, 1.0);
    vFragPos = worldPos.xyz;
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vTexCoord = aTexCoord;
    gl_Position = uProjection * uView * worldPos;
}
)";

static const char* MODEL_FRAGMENT_SHADER = R"(
#version 450 core

in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vFragPos;

out vec4 FragColor;

uniform sampler2D uTexture;
uniform bool uHasTexture;
uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform vec3 uAmbient;
uniform vec3 uViewPos;

void main() {
    vec3 normal = normalize(vNormal);
    
    // Diffuse
    float diff = max(dot(normal, -uLightDir), 0.0);
    vec3 diffuse = diff * uLightColor;
    
    // Specular
    vec3 viewDir = normalize(uViewPos - vFragPos);
    vec3 reflectDir = reflect(uLightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = spec * uLightColor * 0.3;
    
    // Base color
    vec3 baseColor;
    if (uHasTexture) {
        baseColor = texture(uTexture, vTexCoord).rgb;
    } else {
        baseColor = vec3(0.7, 0.7, 0.75);
    }
    
    vec3 result = (uAmbient + diffuse + specular) * baseColor;
    FragColor = vec4(result, 1.0);
}
)";

static const char* GRID_VERTEX_SHADER = R"(
#version 450 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec4 aColor;

out vec4 vColor;

uniform mat4 uProjection;
uniform mat4 uView;

void main() {
    vColor = aColor;
    gl_Position = uProjection * uView * vec4(aPosition, 1.0);
}
)";

static const char* GRID_FRAGMENT_SHADER = R"(
#version 450 core

in vec4 vColor;
out vec4 FragColor;

void main() {
    FragColor = vColor;
}
)";

Renderer::Renderer() = default;

Renderer::~Renderer() {
    if (m_GridVAO) glDeleteVertexArrays(1, &m_GridVAO);
    if (m_GridVBO) glDeleteBuffers(1, &m_GridVBO);
    if (m_DefaultTexture) glDeleteTextures(1, &m_DefaultTexture);
    if (m_CurrentTexture && m_CurrentTexture != m_DefaultTexture) {
        glDeleteTextures(1, &m_CurrentTexture);
    }
}

bool Renderer::Initialize() {
    CreateShaders();
    CreateGridBuffers();
    m_DefaultTexture = TextureLoader::CreateDefaultTexture();
    m_CurrentTexture = m_DefaultTexture;
    return true;
}

void Renderer::CreateShaders() {
    m_ModelShader = std::make_unique<Shader>();
    m_ModelShader->LoadFromSource(MODEL_VERTEX_SHADER, MODEL_FRAGMENT_SHADER);
    
    m_GridShader = std::make_unique<Shader>();
    m_GridShader->LoadFromSource(GRID_VERTEX_SHADER, GRID_FRAGMENT_SHADER);
}

void Renderer::CreateGridBuffers() {
    const float size = 1000.0f;
    const int divisions = 50;
    const float step = size * 2.0f / divisions;
    
    std::vector<float> vertices;
    
    // Grid lines
    glm::vec4 gridColor(0.3f, 0.3f, 0.35f, 1.0f);
    glm::vec4 axisColorX(0.8f, 0.2f, 0.2f, 1.0f);
    glm::vec4 axisColorZ(0.2f, 0.2f, 0.8f, 1.0f);
    
    for (int i = 0; i <= divisions; i++) {
        float pos = -size + i * step;
        glm::vec4 color = (i == divisions / 2) ? axisColorX : gridColor;
        
        // Lines parallel to X
        vertices.insert(vertices.end(), {-size, 0.0f, pos, color.r, color.g, color.b, color.a});
        vertices.insert(vertices.end(), { size, 0.0f, pos, color.r, color.g, color.b, color.a});
        
        color = (i == divisions / 2) ? axisColorZ : gridColor;
        
        // Lines parallel to Z
        vertices.insert(vertices.end(), {pos, 0.0f, -size, color.r, color.g, color.b, color.a});
        vertices.insert(vertices.end(), {pos, 0.0f,  size, color.r, color.g, color.b, color.a});
    }
    
    m_GridVertexCount = static_cast<int>(vertices.size()) / 7;
    
    glGenVertexArrays(1, &m_GridVAO);
    glGenBuffers(1, &m_GridVBO);
    
    glBindVertexArray(m_GridVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_GridVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

void Renderer::UploadModel(BMDModel& model) {
    // Clean up old buffers
    if (model.VAO) glDeleteVertexArrays(1, &model.VAO);
    if (model.VBO) glDeleteBuffers(1, &model.VBO);
    if (model.EBO) glDeleteBuffers(1, &model.EBO);
    
    glGenVertexArrays(1, &model.VAO);
    glGenBuffers(1, &model.VBO);
    glGenBuffers(1, &model.EBO);
    
    glBindVertexArray(model.VAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, model.VBO);
    glBufferData(GL_ARRAY_BUFFER, model.vertices.size() * sizeof(Vertex), 
                 model.vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, model.indices.size() * sizeof(uint32_t),
                 model.indices.data(), GL_STATIC_DRAW);
    
    // Position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                          (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(0);
    
    // Normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(1);
    
    // Texture coordinates
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)offsetof(Vertex, texCoord));
    glEnableVertexAttribArray(2);
    
    // Bone indices
    glVertexAttribIPointer(3, 4, GL_INT, sizeof(Vertex),
                           (void*)offsetof(Vertex, boneIndices));
    glEnableVertexAttribArray(3);
    
    // Bone weights
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)offsetof(Vertex, boneWeights));
    glEnableVertexAttribArray(4);
    
    glBindVertexArray(0);
    
    // Reset texture
    m_CurrentTexture = m_DefaultTexture;
}

void Renderer::DrawModel(const BMDModel& model, const glm::mat4& projection,
                         const glm::mat4& view, const glm::mat4& modelMatrix,
                         bool wireframe, int animIndex, int frame) {
    if (!model.VAO) return;
    
    m_ModelShader->Use();
    m_ModelShader->SetMat4("uProjection", projection);
    m_ModelShader->SetMat4("uView", view);
    m_ModelShader->SetMat4("uModel", modelMatrix);
    
    // Lighting
    glm::vec3 lightDir = glm::normalize(glm::vec3(0.5f, -1.0f, 0.3f));
    m_ModelShader->SetVec3("uLightDir", lightDir);
    m_ModelShader->SetVec3("uLightColor", glm::vec3(1.0f, 0.98f, 0.95f));
    m_ModelShader->SetVec3("uAmbient", glm::vec3(0.3f, 0.3f, 0.35f));
    
    // View position for specular
    glm::mat4 invView = glm::inverse(view);
    glm::vec3 viewPos(invView[3]);
    m_ModelShader->SetVec3("uViewPos", viewPos);
    
    // Texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_CurrentTexture);
    m_ModelShader->SetInt("uTexture", 0);
    m_ModelShader->SetInt("uHasTexture", m_CurrentTexture != m_DefaultTexture ? 1 : 0);
    
    glBindVertexArray(model.VAO);
    
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(model.indices.size()), 
                   GL_UNSIGNED_INT, nullptr);
    
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    glBindVertexArray(0);
}

void Renderer::DrawGrid(const glm::mat4& projection, const glm::mat4& view,
                        float size, int divisions) {
    m_GridShader->Use();
    m_GridShader->SetMat4("uProjection", projection);
    m_GridShader->SetMat4("uView", view);
    
    glBindVertexArray(m_GridVAO);
    glDrawArrays(GL_LINES, 0, m_GridVertexCount);
    glBindVertexArray(0);
}

void Renderer::SetModelTexture(GLuint textureID) {
    if (m_CurrentTexture != m_DefaultTexture) {
        glDeleteTextures(1, &m_CurrentTexture);
    }
    m_CurrentTexture = textureID;
}
