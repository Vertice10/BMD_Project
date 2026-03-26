#pragma once

#include <glad/glad.h>
#include <string>
#include <vector>

class TextureLoader {
public:
    static GLuint LoadTexture(const std::string& filepath);
    static GLuint CreateDefaultTexture();

private:
    static bool LoadOZJ(const std::string& filepath, std::vector<uint8_t>& imageData, 
                        int& width, int& height, int& channels);
    static bool LoadOZT(const std::string& filepath, std::vector<uint8_t>& imageData,
                        int& width, int& height, int& channels);
    static void DecryptOZData(std::vector<uint8_t>& data);
};
