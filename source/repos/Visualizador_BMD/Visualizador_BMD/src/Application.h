#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <memory>
#include <string>

#include "BMDLoader.h"
#include "Renderer.h"
#include "Camera.h"

class Application {
public:
    Application();
    ~Application();

    bool Initialize(int width, int height, const std::string& title);
    void Run();

private:
    void ProcessInput();
    void Update(float deltaTime);
    void RenderUI();
    void RenderScene();
    
    void OpenBMDFile();
    void OpenTextureFile();
    void ResetCamera();
    
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void DropCallback(GLFWwindow* window, int count, const char** paths);

private:
    GLFWwindow* m_Window = nullptr;
    int m_Width = 1600;
    int m_Height = 900;
    
    std::unique_ptr<Renderer> m_Renderer;
    std::unique_ptr<Camera> m_Camera;
    std::unique_ptr<BMDModel> m_CurrentModel;
    
    // UI State
    bool m_ShowGrid = true;
    bool m_ShowWireframe = false;
    bool m_AutoRotate = false;
    float m_AutoRotateSpeed = 30.0f;
    float m_ModelScale = 1.0f;
    glm::vec3 m_BackgroundColor = glm::vec3(0.15f, 0.15f, 0.18f);
    glm::vec3 m_ModelRotation = glm::vec3(0.0f);
    
    // Mouse state
    bool m_MouseDragging = false;
    bool m_MouseMiddleDragging = false;
    glm::vec2 m_LastMousePos = glm::vec2(0.0f);
    
    // File info
    std::string m_LoadedBMDPath;
    std::string m_LoadedTexturePath;
    
    // Animation
    int m_CurrentAnimation = 0;
    float m_AnimationTime = 0.0f;
    bool m_PlayAnimation = true;
    float m_AnimationSpeed = 1.0f;
};
