#include "BMDLoader.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <algorithm>

// MU Online BMD XOR encryption keys (common keys used in various versions)
static const uint8_t XOR_KEY_1[] = {
    0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27,
    0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2
};

static const uint8_t XOR_KEY_2[] = {
    0xFC, 0xCF, 0xAB, 0x12, 0x34, 0x56, 0x78, 0x9A,
    0xBC, 0xDE, 0xF0, 0x11, 0x22, 0x33, 0x44, 0x55
};

std::unique_ptr<BMDModel> BMDLoader::Load(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "Failed to open BMD file: " << filepath << std::endl;
        return nullptr;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(size);
    if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) {
        std::cerr << "Failed to read BMD file" << std::endl;
        return nullptr;
    }
    file.close();

    // Try to detect and decrypt if needed
    bool encrypted = false;
    if (size > 4) {
        // Check if it's encrypted (doesn't start with 'B', 'M', 'D')
        if (buffer[0] != 'B' || buffer[1] != 'M' || buffer[2] != 'D') {
            encrypted = true;
            DecryptData(buffer);
        }
    }

    auto model = std::make_unique<BMDModel>();
    
    // Parse the BMD data
    size_t offset = 0;
    
    // Read header (simplified for common BMD format)
    if (buffer.size() < sizeof(BMDHeader)) {
        // Try alternative parsing for older formats
        std::cerr << "BMD file too small or invalid format" << std::endl;
        return nullptr;
    }

    // Version detection and parsing
    uint8_t version = buffer[3]; // Version byte position varies
    
    // Parse based on detected format
    // MU Online BMD files have various versions, we'll support the most common ones
    
    offset = 0;
    
    // Read model name (first 32 bytes typically)
    char nameBuffer[33] = {0};
    std::memcpy(nameBuffer, buffer.data() + offset, std::min<size_t>(32, buffer.size()));
    model->name = nameBuffer;
    offset += 32;
    
    if (offset + 6 > buffer.size()) {
        std::cerr << "Invalid BMD structure" << std::endl;
        return nullptr;
    }
    
    // Read counts
    uint16_t numMeshes = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
    offset += 2;
    uint16_t numBones = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
    offset += 2;
    uint16_t numActions = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
    offset += 2;

    // Sanity checks
    if (numMeshes > 1000 || numBones > 500 || numActions > 500) {
        // Try alternative offset
        offset = 4;
        numMeshes = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
        offset += 2;
        numBones = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
        offset += 2;
        numActions = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
        offset += 2;
    }

    // Still invalid? Try another common format
    if (numMeshes > 1000 || numBones > 500) {
        std::cerr << "Warning: Unusual mesh/bone counts, attempting recovery" << std::endl;
        numMeshes = std::min<uint16_t>(numMeshes, 100);
        numBones = std::min<uint16_t>(numBones, 100);
        numActions = std::min<uint16_t>(numActions, 50);
    }

    std::cout << "Loading BMD: " << model->name << std::endl;
    std::cout << "Meshes: " << numMeshes << ", Bones: " << numBones 
              << ", Actions: " << numActions << std::endl;

    // Read bones
    model->bones.resize(numBones);
    for (uint16_t i = 0; i < numBones && offset + 64 <= buffer.size(); i++) {
        Bone& bone = model->bones[i];
        
        // Bone name
        char boneName[33] = {0};
        std::memcpy(boneName, buffer.data() + offset, 32);
        bone.name = boneName;
        offset += 32;
        
        // Parent index
        bone.parentIndex = *reinterpret_cast<int16_t*>(buffer.data() + offset);
        offset += 2;
        
        // Skip padding
        offset += 2;
        
        // Position and rotation
        glm::vec3 pos, rot;
        std::memcpy(&pos, buffer.data() + offset, 12);
        offset += 12;
        std::memcpy(&rot, buffer.data() + offset, 12);
        offset += 12;
        
        // Build local transform
        bone.localTransform = glm::mat4(1.0f);
        bone.localTransform = glm::translate(bone.localTransform, pos);
        bone.localTransform = glm::rotate(bone.localTransform, rot.x, glm::vec3(1, 0, 0));
        bone.localTransform = glm::rotate(bone.localTransform, rot.y, glm::vec3(0, 1, 0));
        bone.localTransform = glm::rotate(bone.localTransform, rot.z, glm::vec3(0, 0, 1));
        
        bone.offsetMatrix = glm::inverse(bone.localTransform);
    }

    // Read meshes
    for (uint16_t m = 0; m < numMeshes && offset < buffer.size(); m++) {
        Mesh mesh;
        mesh.startIndex = static_cast<uint32_t>(model->indices.size());
        
        // Read vertex count
        if (offset + 2 > buffer.size()) break;
        uint16_t numVertices = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
        offset += 2;
        
        // Read triangle count
        if (offset + 2 > buffer.size()) break;
        uint16_t numTriangles = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
        offset += 2;
        
        // Sanity check
        if (numVertices > 65000 || numTriangles > 65000) {
            std::cerr << "Invalid vertex/triangle count in mesh " << m << std::endl;
            continue;
        }

        uint32_t baseVertex = static_cast<uint32_t>(model->vertices.size());
        
        // Read vertices
        for (uint16_t v = 0; v < numVertices && offset + 32 <= buffer.size(); v++) {
            Vertex vertex;
            
            // Position
            std::memcpy(&vertex.position, buffer.data() + offset, 12);
            offset += 12;
            
            // Normal
            std::memcpy(&vertex.normal, buffer.data() + offset, 12);
            offset += 12;
            
            // Texture coordinates
            std::memcpy(&vertex.texCoord, buffer.data() + offset, 8);
            offset += 8;
            
            // Bone index (if present)
            if (offset + 2 <= buffer.size()) {
                int16_t boneIdx = *reinterpret_cast<int16_t*>(buffer.data() + offset);
                offset += 2;
                vertex.boneIndices = glm::ivec4(boneIdx, 0, 0, 0);
                vertex.boneWeights = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f);
            } else {
                vertex.boneIndices = glm::ivec4(0);
                vertex.boneWeights = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f);
            }
            
            model->vertices.push_back(vertex);
        }
        
        // Read triangles
        for (uint16_t t = 0; t < numTriangles && offset + 6 <= buffer.size(); t++) {
            uint16_t idx0 = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
            offset += 2;
            uint16_t idx1 = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
            offset += 2;
            uint16_t idx2 = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
            offset += 2;
            
            model->indices.push_back(baseVertex + idx0);
            model->indices.push_back(baseVertex + idx1);
            model->indices.push_back(baseVertex + idx2);
            
            // Skip additional triangle data if present (normals, texture index)
            if (offset + 14 <= buffer.size()) {
                offset += 14; // Skip face normal (12) + texture index (2)
            }
        }
        
        mesh.indexCount = static_cast<uint32_t>(model->indices.size()) - mesh.startIndex;
        mesh.name = "Mesh_" + std::to_string(m);
        model->meshes.push_back(mesh);
    }

    // Read animations
    for (uint16_t a = 0; a < numActions && offset < buffer.size(); a++) {
        Animation anim;
        
        // Read frame count
        if (offset + 2 > buffer.size()) break;
        uint16_t numFrames = *reinterpret_cast<uint16_t*>(buffer.data() + offset);
        offset += 2;
        
        if (numFrames > 1000) {
            std::cerr << "Invalid frame count for animation " << a << std::endl;
            continue;
        }
        
        anim.numFrames = numFrames;
        anim.name = "Animation_" + std::to_string(a);
        anim.duration = numFrames / 24.0f;
        
        // Read bone frames
        anim.boneFrames.resize(numBones);
        for (uint16_t b = 0; b < numBones; b++) {
            anim.boneFrames[b].resize(numFrames);
            
            for (uint16_t f = 0; f < numFrames && offset + 28 <= buffer.size(); f++) {
                BMDAnimationFrame& frame = anim.boneFrames[b][f];
                
                // Position
                std::memcpy(&frame.position, buffer.data() + offset, 12);
                offset += 12;
                
                // Rotation (Euler angles, convert to quaternion)
                glm::vec3 euler;
                std::memcpy(&euler, buffer.data() + offset, 12);
                offset += 12;
                
                frame.rotation = glm::quat(euler);
                
                // Skip additional data if present
                offset += 4;
            }
        }
        
        if (!anim.boneFrames.empty() && !anim.boneFrames[0].empty()) {
            model->animations.push_back(std::move(anim));
        }
    }

    // Calculate bounding box
    CalculateBoundingBox(*model);

    // If no geometry was loaded, create a placeholder
    if (model->vertices.empty()) {
        std::cerr << "Warning: No vertices loaded, creating placeholder geometry" << std::endl;
        
        // Create a simple cube as placeholder
        float s = 50.0f;
        model->vertices = {
            {{-s, -s, -s}, {0, 0, -1}, {0, 0}, {0, 0, 0, 0}, {1, 0, 0, 0}},
            {{ s, -s, -s}, {0, 0, -1}, {1, 0}, {0, 0, 0, 0}, {1, 0, 0, 0}},
            {{ s,  s, -s}, {0, 0, -1}, {1, 1}, {0, 0, 0, 0}, {1, 0, 0, 0}},
            {{-s,  s, -s}, {0, 0, -1}, {0, 1}, {0, 0, 0, 0}, {1, 0, 0, 0}},
            {{-s, -s,  s}, {0, 0,  1}, {0, 0}, {0, 0, 0, 0}, {1, 0, 0, 0}},
            {{ s, -s,  s}, {0, 0,  1}, {1, 0}, {0, 0, 0, 0}, {1, 0, 0, 0}},
            {{ s,  s,  s}, {0, 0,  1}, {1, 1}, {0, 0, 0, 0}, {1, 0, 0, 0}},
            {{-s,  s,  s}, {0, 0,  1}, {0, 1}, {0, 0, 0, 0}, {1, 0, 0, 0}},
        };
        model->indices = {
            0, 1, 2, 2, 3, 0,  // Front
            4, 6, 5, 6, 4, 7,  // Back
            0, 4, 5, 5, 1, 0,  // Bottom
            2, 6, 7, 7, 3, 2,  // Top
            0, 3, 7, 7, 4, 0,  // Left
            1, 5, 6, 6, 2, 1   // Right
        };
        
        Mesh mesh;
        mesh.name = "Placeholder";
        mesh.startIndex = 0;
        mesh.indexCount = 36;
        model->meshes.push_back(mesh);
        
        CalculateBoundingBox(*model);
    }

    std::cout << "Loaded " << model->vertices.size() << " vertices, " 
              << model->indices.size() / 3 << " triangles" << std::endl;

    return model;
}

bool BMDLoader::DecryptData(std::vector<uint8_t>& data) {
    // Try XOR decryption with common MU Online keys
    for (size_t i = 0; i < data.size(); i++) {
        data[i] ^= XOR_KEY_1[i % sizeof(XOR_KEY_1)];
    }
    
    // Check if decryption was successful
    if (data.size() > 3 && data[0] == 'B' && data[1] == 'M' && data[2] == 'D') {
        return true;
    }
    
    // Try second key
    for (size_t i = 0; i < data.size(); i++) {
        data[i] ^= XOR_KEY_1[i % sizeof(XOR_KEY_1)]; // Undo first key
        data[i] ^= XOR_KEY_2[i % sizeof(XOR_KEY_2)];
    }
    
    if (data.size() > 3 && data[0] == 'B' && data[1] == 'M' && data[2] == 'D') {
        return true;
    }
    
    // Undo and return as-is
    for (size_t i = 0; i < data.size(); i++) {
        data[i] ^= XOR_KEY_2[i % sizeof(XOR_KEY_2)];
    }
    
    return false;
}

void BMDLoader::CalculateBoundingBox(BMDModel& model) {
    if (model.vertices.empty()) {
        model.boundingBoxMin = glm::vec3(0.0f);
        model.boundingBoxMax = glm::vec3(0.0f);
        return;
    }

    model.boundingBoxMin = model.vertices[0].position;
    model.boundingBoxMax = model.vertices[0].position;

    for (const auto& vertex : model.vertices) {
        model.boundingBoxMin = glm::min(model.boundingBoxMin, vertex.position);
        model.boundingBoxMax = glm::max(model.boundingBoxMax, vertex.position);
    }
}

glm::mat4 BMDLoader::CalculateBoneMatrix(const BMDModel& model, int boneIndex, 
                                          int animIndex, int frame) {
    if (boneIndex < 0 || boneIndex >= static_cast<int>(model.bones.size())) {
        return glm::mat4(1.0f);
    }

    const Bone& bone = model.bones[boneIndex];
    glm::mat4 localMatrix = bone.localTransform;

    // Apply animation if available
    if (animIndex >= 0 && animIndex < static_cast<int>(model.animations.size())) {
        const Animation& anim = model.animations[animIndex];
        if (boneIndex < static_cast<int>(anim.boneFrames.size()) && 
            frame < static_cast<int>(anim.boneFrames[boneIndex].size())) {
            const BMDAnimationFrame& animFrame = anim.boneFrames[boneIndex][frame];
            
            localMatrix = glm::translate(glm::mat4(1.0f), animFrame.position);
            localMatrix *= glm::mat4_cast(animFrame.rotation);
        }
    }

    // Combine with parent
    if (bone.parentIndex >= 0) {
        glm::mat4 parentMatrix = CalculateBoneMatrix(model, bone.parentIndex, animIndex, frame);
        return parentMatrix * localMatrix;
    }

    return localMatrix;
}
