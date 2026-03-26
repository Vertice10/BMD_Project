#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#include <string>
#include <memory>
#include <cstdint>

// BMD File structures based on MU Online format
#pragma pack(push, 1)

struct BMDHeader {
    char magic[4];          // "BMD\0" or version identifier
    uint8_t version;        // Format version
    char name[32];          // Model name
    uint16_t numMeshes;     // Number of meshes
    uint16_t numBones;      // Number of bones
    uint16_t numAnimations; // Number of animations
};

struct BMDVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
    int boneIndex;
    float boneWeight;
};

struct BMDTriangle {
    uint16_t indices[3];
    glm::vec3 normal;
    uint16_t textureIndex;
};

struct BMDBone {
    char name[32];
    int16_t parentIndex;
    glm::vec3 position;
    glm::vec3 rotation;
};

struct BMDAnimationFrame {
    glm::vec3 position;
    glm::quat rotation;
};

#pragma pack(pop)

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
    glm::ivec4 boneIndices;
    glm::vec4 boneWeights;
};

struct Mesh {
    std::string name;
    uint32_t startIndex;
    uint32_t indexCount;
    uint32_t textureIndex;
};

struct Bone {
    std::string name;
    int parentIndex;
    glm::mat4 offsetMatrix;
    glm::mat4 localTransform;
};

struct Animation {
    std::string name;
    int numFrames;
    float duration;
    std::vector<std::vector<BMDAnimationFrame>> boneFrames; // [bone][frame]
};

struct BMDModel {
    std::string name;
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<Mesh> meshes;
    std::vector<Bone> bones;
    std::vector<Animation> animations;
    glm::vec3 boundingBoxMin;
    glm::vec3 boundingBoxMax;
    
    // OpenGL handles
    uint32_t VAO = 0;
    uint32_t VBO = 0;
    uint32_t EBO = 0;
    uint32_t textureID = 0;
};

class BMDLoader {
public:
    static std::unique_ptr<BMDModel> Load(const std::string& filepath);
    
private:
    static bool DecryptData(std::vector<uint8_t>& data);
    static void CalculateBoundingBox(BMDModel& model);
    static glm::mat4 CalculateBoneMatrix(const BMDModel& model, int boneIndex, 
                                          int animIndex, int frame);
};
