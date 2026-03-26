#include "Application.h"
#include "Shader.h"
#include "Texture.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <nfd.h>

#include <iostream>
#include <filesystem>

Application::Application() = default;

Application::~Application() {
    if (m_Window) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(m_Window);
        glfwTerminate();
    }
    NFD_Quit();
}

bool Application::Initialize(int width, int height, const std::string& title) {
    m_Width = width;
    m_Height = height;

    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    m_Window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!m_Window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_Window);
    glfwSwapInterval(1);

    // Set callbacks
    glfwSetWindowUserPointer(m_Window, this);
    glfwSetFramebufferSizeCallback(m_Window, FramebufferSizeCallback);
    glfwSetScrollCallback(m_Window, ScrollCallback);
    glfwSetMouseButtonCallback(m_Window, MouseButtonCallback);
    glfwSetCursorPosCallback(m_Window, CursorPosCallback);
    glfwSetDropCallback(m_Window, DropCallback);

    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return false;
    }

    // Initialize NFD
    NFD_Init();

    // OpenGL settings
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    //io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    
    // Modern dark style
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;
    style.PopupBorderSize = 0.0f;
    style.WindowPadding = ImVec2(12, 12);
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(8, 6);
    
    // Custom colors
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.14f, 0.95f);
    colors[ImGuiCol_Header] = ImVec4(0.22f, 0.45f, 0.72f, 0.80f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.52f, 0.82f, 0.80f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.30f, 0.58f, 0.90f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.22f, 0.45f, 0.72f, 0.80f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.26f, 0.52f, 0.82f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.58f, 0.90f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.18f, 0.18f, 0.22f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.22f, 0.22f, 0.28f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.26f, 0.26f, 0.32f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.22f, 0.45f, 0.72f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.30f, 0.58f, 0.90f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.30f, 0.58f, 0.90f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);

    ImGui_ImplGlfw_InitForOpenGL(m_Window, true);
    ImGui_ImplOpenGL3_Init("#version 450");

    // Initialize renderer and camera
    m_Renderer = std::make_unique<Renderer>();
    if (!m_Renderer->Initialize()) {
        std::cerr << "Failed to initialize renderer" << std::endl;
        return false;
    }

    m_Camera = std::make_unique<Camera>();
    m_Camera->SetPosition(glm::vec3(0.0f, 100.0f, 300.0f));
    m_Camera->SetTarget(glm::vec3(0.0f, 50.0f, 0.0f));

    return true;
}

void Application::Run() {
    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(m_Window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glfwPollEvents();
        ProcessInput();
        Update(deltaTime);

        // Clear
        glClearColor(m_BackgroundColor.r, m_BackgroundColor.g, m_BackgroundColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Render scene
        RenderScene();

        // Render UI
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        RenderUI();
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(m_Window);
    }
}

void Application::ProcessInput() {
    if (glfwGetKey(m_Window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(m_Window, true);
    }
}

void Application::Update(float deltaTime) {
    // Auto rotation
    if (m_AutoRotate) {
        m_ModelRotation.y += m_AutoRotateSpeed * deltaTime;
        if (m_ModelRotation.y > 360.0f) m_ModelRotation.y -= 360.0f;
    }

    // Animation update
    if (m_CurrentModel && m_PlayAnimation && !m_CurrentModel->animations.empty()) {
        m_AnimationTime += deltaTime * m_AnimationSpeed;
        
        const auto& anim = m_CurrentModel->animations[m_CurrentAnimation];
        float duration = static_cast<float>(anim.numFrames) / 24.0f; // Assume 24 FPS
        if (m_AnimationTime > duration) {
            m_AnimationTime = 0.0f;
        }
    }
}

void Application::RenderScene() {
    float aspect = static_cast<float>(m_Width) / static_cast<float>(m_Height);
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 10000.0f);
    glm::mat4 view = m_Camera->GetViewMatrix();

    // Draw grid
    if (m_ShowGrid) {
        m_Renderer->DrawGrid(projection, view, 1000.0f, 50);
    }

    // Draw model
    if (m_CurrentModel) {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, glm::radians(m_ModelRotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, glm::radians(m_ModelRotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(m_ModelRotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
        model = glm::scale(model, glm::vec3(m_ModelScale));

        int animFrame = 0;
        if (!m_CurrentModel->animations.empty()) {
            const auto& anim = m_CurrentModel->animations[m_CurrentAnimation];
            animFrame = static_cast<int>(m_AnimationTime * 24.0f) % anim.numFrames;
        }

        m_Renderer->DrawModel(*m_CurrentModel, projection, view, model, 
                              m_ShowWireframe, m_CurrentAnimation, animFrame);
    }
}

void Application::RenderUI() {
    // Main menu bar
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open BMD...", "Ctrl+O")) {
                OpenBMDFile();
            }
            if (ImGui::MenuItem("Open Texture...", "Ctrl+T")) {
                OpenTextureFile();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Esc")) {
                glfwSetWindowShouldClose(m_Window, true);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Show Grid", nullptr, &m_ShowGrid);
            ImGui::MenuItem("Wireframe", nullptr, &m_ShowWireframe);
            ImGui::MenuItem("Auto Rotate", nullptr, &m_AutoRotate);
            ImGui::Separator();
            if (ImGui::MenuItem("Reset Camera")) {
                ResetCamera();
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    // Left panel - Controls
    ImGui::SetNextWindowPos(ImVec2(10, 35), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320, 500), ImGuiCond_FirstUseEver);
    
    if (ImGui::Begin("Controls", nullptr, ImGuiWindowFlags_NoCollapse)) {
        // File section
        if (ImGui::CollapsingHeader("File", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::Button("Open BMD", ImVec2(-1, 32))) {
                OpenBMDFile();
            }
            if (ImGui::Button("Open Texture", ImVec2(-1, 32))) {
                OpenTextureFile();
            }
            
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            
            ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Loaded Files:");
            if (!m_LoadedBMDPath.empty()) {
                std::string filename = std::filesystem::path(m_LoadedBMDPath).filename().string();
                ImGui::Text("BMD: %s", filename.c_str());
            } else {
                ImGui::TextDisabled("BMD: (none)");
            }
            if (!m_LoadedTexturePath.empty()) {
                std::string filename = std::filesystem::path(m_LoadedTexturePath).filename().string();
                ImGui::Text("Texture: %s", filename.c_str());
            } else {
                ImGui::TextDisabled("Texture: (none)");
            }
        }

        ImGui::Spacing();

        // Model info
        if (m_CurrentModel && ImGui::CollapsingHeader("Model Info", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Vertices: %zu", m_CurrentModel->vertices.size());
            ImGui::Text("Triangles: %zu", m_CurrentModel->indices.size() / 3);
            ImGui::Text("Meshes: %zu", m_CurrentModel->meshes.size());
            ImGui::Text("Bones: %zu", m_CurrentModel->bones.size());
            ImGui::Text("Animations: %zu", m_CurrentModel->animations.size());
        }

        ImGui::Spacing();

        // Transform
        if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("Scale", &m_ModelScale, 0.01f, 10.0f, "%.2f");
            ImGui::SliderFloat("Rotation X", &m_ModelRotation.x, -180.0f, 180.0f, "%.1f°");
            ImGui::SliderFloat("Rotation Y", &m_ModelRotation.y, -180.0f, 180.0f, "%.1f°");
            ImGui::SliderFloat("Rotation Z", &m_ModelRotation.z, -180.0f, 180.0f, "%.1f°");
            
            if (ImGui::Button("Reset Transform", ImVec2(-1, 28))) {
                m_ModelScale = 1.0f;
                m_ModelRotation = glm::vec3(0.0f);
            }
        }

        ImGui::Spacing();

        // Animation
        if (m_CurrentModel && !m_CurrentModel->animations.empty() && 
            ImGui::CollapsingHeader("Animation", ImGuiTreeNodeFlags_DefaultOpen)) {
            
            // Animation selector
            std::vector<const char*> animNames;
            for (const auto& anim : m_CurrentModel->animations) {
                animNames.push_back(anim.name.c_str());
            }
            ImGui::Combo("Animation", &m_CurrentAnimation, animNames.data(), 
                        static_cast<int>(animNames.size()));
            
            ImGui::Checkbox("Play", &m_PlayAnimation);
            ImGui::SameLine();
            if (ImGui::Button("Reset")) {
                m_AnimationTime = 0.0f;
            }
            
            ImGui::SliderFloat("Speed", &m_AnimationSpeed, 0.1f, 3.0f, "%.1fx");
            
            const auto& anim = m_CurrentModel->animations[m_CurrentAnimation];
            int currentFrame = static_cast<int>(m_AnimationTime * 24.0f) % anim.numFrames;
            ImGui::Text("Frame: %d / %d", currentFrame, anim.numFrames);
            
            // Frame scrubber
            float frameFloat = static_cast<float>(currentFrame);
            if (ImGui::SliderFloat("Frame", &frameFloat, 0.0f, 
                                   static_cast<float>(anim.numFrames - 1), "%.0f")) {
                m_AnimationTime = frameFloat / 24.0f;
                m_PlayAnimation = false;
            }
        }

        ImGui::Spacing();

        // Display settings
        if (ImGui::CollapsingHeader("Display", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Show Grid", &m_ShowGrid);
            ImGui::Checkbox("Wireframe", &m_ShowWireframe);
            ImGui::Checkbox("Auto Rotate", &m_AutoRotate);
            if (m_AutoRotate) {
                ImGui::SliderFloat("Rotate Speed", &m_AutoRotateSpeed, 1.0f, 120.0f, "%.0f°/s");
            }
            ImGui::ColorEdit3("Background", &m_BackgroundColor.x);
        }
    }
    ImGui::End();

    // Instructions panel (bottom right)
    ImGui::SetNextWindowPos(ImVec2(m_Width - 280.0f, m_Height - 120.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(270, 110), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.7f);
    
    if (ImGui::Begin("Help", nullptr, 
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | 
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar)) {
        ImGui::TextColored(ImVec4(0.7f, 0.85f, 1.0f, 1.0f), "Controls:");
        ImGui::BulletText("Left Mouse: Rotate");
        ImGui::BulletText("Middle Mouse: Pan");
        ImGui::BulletText("Scroll: Zoom");
        ImGui::BulletText("Drag & Drop: Load file");
    }
    ImGui::End();
}

void Application::OpenBMDFile() {
    nfdchar_t* outPath = nullptr;
    nfdfilteritem_t filterItem[1] = {{"BMD Files", "bmd"}};
    
    nfdresult_t result = NFD_OpenDialog(&outPath, filterItem, 1, nullptr);
    if (result == NFD_OKAY) {
        m_CurrentModel = BMDLoader::Load(outPath);
        if (m_CurrentModel) {
            m_LoadedBMDPath = outPath;
            m_Renderer->UploadModel(*m_CurrentModel);
            ResetCamera();
            m_CurrentAnimation = 0;
            m_AnimationTime = 0.0f;
        }
        NFD_FreePath(outPath);
    }
}

void Application::OpenTextureFile() {
    if (!m_CurrentModel) return;
    
    nfdchar_t* outPath = nullptr;
    nfdfilteritem_t filterItem[1] = {{"Texture Files", "jpg,png,tga,bmp,ozj,ozt"}};
    
    nfdresult_t result = NFD_OpenDialog(&outPath, filterItem, 1, nullptr);
    if (result == NFD_OKAY) {
        GLuint texture = TextureLoader::LoadTexture(outPath);
        if (texture != 0) {
            m_LoadedTexturePath = outPath;
            m_Renderer->SetModelTexture(texture);
        }
        NFD_FreePath(outPath);
    }
}

void Application::ResetCamera() {
    m_Camera->SetPosition(glm::vec3(0.0f, 100.0f, 300.0f));
    m_Camera->SetTarget(glm::vec3(0.0f, 50.0f, 0.0f));
    m_ModelRotation = glm::vec3(0.0f);
    m_ModelScale = 1.0f;
}

// Static callbacks
void Application::FramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    app->m_Width = width;
    app->m_Height = height;
    glViewport(0, 0, width, height);
}

void Application::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
    
    app->m_Camera->Zoom(static_cast<float>(yoffset) * 20.0f);
}

void Application::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
    
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        app->m_MouseDragging = (action == GLFW_PRESS);
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        app->m_MouseMiddleDragging = (action == GLFW_PRESS);
    }
}

void Application::CursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    
    glm::vec2 currentPos(static_cast<float>(xpos), static_cast<float>(ypos));
    glm::vec2 delta = currentPos - app->m_LastMousePos;
    
    ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
        if (app->m_MouseDragging) {
            app->m_Camera->Rotate(delta.x * 0.3f, delta.y * 0.3f);
        }
        if (app->m_MouseMiddleDragging) {
            app->m_Camera->Pan(-delta.x * 0.5f, delta.y * 0.5f);
        }
    }
    
    app->m_LastMousePos = currentPos;
}

void Application::DropCallback(GLFWwindow* window, int count, const char** paths) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    
    for (int i = 0; i < count; i++) {
        std::string path = paths[i];
        std::string ext = std::filesystem::path(path).extension().string();
        
        // Convert to lowercase
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        
        if (ext == ".bmd") {
            app->m_CurrentModel = BMDLoader::Load(path);
            if (app->m_CurrentModel) {
                app->m_LoadedBMDPath = path;
                app->m_Renderer->UploadModel(*app->m_CurrentModel);
                app->ResetCamera();
                app->m_CurrentAnimation = 0;
                app->m_AnimationTime = 0.0f;
            }
        }
        else if (ext == ".jpg" || ext == ".png" || ext == ".tga" || 
                 ext == ".bmp" || ext == ".ozj" || ext == ".ozt") {
            if (app->m_CurrentModel) {
                GLuint texture = TextureLoader::LoadTexture(path);
                if (texture != 0) {
                    app->m_LoadedTexturePath = path;
                    app->m_Renderer->SetModelTexture(texture);
                }
            }
        }
    }
}
