#include "Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <fstream>
#include <iostream>
#include <algorithm>
#include <filesystem>

// MU Online OZJ/OZT decryption key
static const uint8_t OZ_KEY[] = {
    0xFC, 0xCF, 0xAB, 0x12
};

GLuint TextureLoader::LoadTexture(const std::string& filepath) {
    std::string ext = std::filesystem::path(filepath).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    std::vector<uint8_t> imageData;
    int width, height, channels;
    bool loaded = false;

    if (ext == ".ozj") {
        loaded = LoadOZJ(filepath, imageData, width, height, channels);
    }
    else if (ext == ".ozt") {
        loaded = LoadOZT(filepath, imageData, width, height, channels);
    }
    else {
        // Use stb_image for standard formats
        stbi_set_flip_vertically_on_load(true);
        unsigned char* data = stbi_load(filepath.c_str(), &width, &height, &channels, 0);
        
        if (data) {
            loaded = true;
            imageData.assign(data, data + (width * height * channels));
            stbi_image_free(data);
        }
    }

    if (!loaded || imageData.empty()) {
        std::cerr << "Failed to load texture: " << filepath << std::endl;
        return CreateDefaultTexture();
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLenum format = GL_RGB;
    if (channels == 1) format = GL_RED;
    else if (channels == 3) format = GL_RGB;
    else if (channels == 4) format = GL_RGBA;

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, 
                 GL_UNSIGNED_BYTE, imageData.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    std::cout << "Loaded texture: " << filepath << " (" << width << "x" << height 
              << ", " << channels << " channels)" << std::endl;

    return textureID;
}

GLuint TextureLoader::CreateDefaultTexture() {
    // Create a simple checkerboard texture
    const int size = 64;
    std::vector<uint8_t> data(size * size * 3);
    
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int idx = (y * size + x) * 3;
            bool white = ((x / 8) + (y / 8)) % 2 == 0;
            uint8_t color = white ? 200 : 100;
            data[idx] = color;
            data[idx + 1] = color;
            data[idx + 2] = color;
        }
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    
    return textureID;
}

bool TextureLoader::LoadOZJ(const std::string& filepath, std::vector<uint8_t>& imageData,
                            int& width, int& height, int& channels) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    // Read header (24 bytes for OZJ)
    if (size < 24) return false;
    
    file.seekg(24); // Skip OZJ header
    
    std::vector<uint8_t> compressedData(size - 24);
    if (!file.read(reinterpret_cast<char*>(compressedData.data()), size - 24)) {
        return false;
    }

    // Decrypt
    DecryptOZData(compressedData);

    // OZJ is essentially JPEG data after decryption
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load_from_memory(compressedData.data(), 
                                                 static_cast<int>(compressedData.size()),
                                                 &width, &height, &channels, 0);
    if (!data) {
        // Try without decryption
        file.seekg(24);
        file.read(reinterpret_cast<char*>(compressedData.data()), size - 24);
        data = stbi_load_from_memory(compressedData.data(),
                                      static_cast<int>(compressedData.size()),
                                      &width, &height, &channels, 0);
    }

    if (data) {
        imageData.assign(data, data + (width * height * channels));
        stbi_image_free(data);
        return true;
    }

    return false;
}

bool TextureLoader::LoadOZT(const std::string& filepath, std::vector<uint8_t>& imageData,
                            int& width, int& height, int& channels) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    // OZT header is typically 4 bytes
    if (size < 4) return false;
    
    file.seekg(4); // Skip OZT header
    
    std::vector<uint8_t> compressedData(size - 4);
    if (!file.read(reinterpret_cast<char*>(compressedData.data()), size - 4)) {
        return false;
    }

    // Decrypt
    DecryptOZData(compressedData);

    // OZT is TGA data after decryption
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load_from_memory(compressedData.data(),
                                                 static_cast<int>(compressedData.size()),
                                                 &width, &height, &channels, 0);
    
    if (!data) {
        // Try without decryption
        file.seekg(4);
        file.read(reinterpret_cast<char*>(compressedData.data()), size - 4);
        data = stbi_load_from_memory(compressedData.data(),
                                      static_cast<int>(compressedData.size()),
                                      &width, &height, &channels, 0);
    }

    if (data) {
        imageData.assign(data, data + (width * height * channels));
        stbi_image_free(data);
        return true;
    }

    return false;
}

void TextureLoader::DecryptOZData(std::vector<uint8_t>& data) {
    for (size_t i = 0; i < data.size(); i++) {
        data[i] ^= OZ_KEY[i % sizeof(OZ_KEY)];
    }
}
