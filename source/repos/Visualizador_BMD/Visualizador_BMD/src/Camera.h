#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    Camera();
    
    void SetPosition(const glm::vec3& position);
    void SetTarget(const glm::vec3& target);
    
    void Rotate(float deltaX, float deltaY);
    void Pan(float deltaX, float deltaY);
    void Zoom(float delta);
    
    glm::mat4 GetViewMatrix() const;
    glm::vec3 GetPosition() const { return m_Position; }
    glm::vec3 GetTarget() const { return m_Target; }

private:
    void UpdatePosition();

private:
    glm::vec3 m_Position;
    glm::vec3 m_Target;
    glm::vec3 m_Up;
    
    float m_Distance;
    float m_Yaw;
    float m_Pitch;
    
    float m_MinDistance = 10.0f;
    float m_MaxDistance = 5000.0f;
    float m_MinPitch = -89.0f;
    float m_MaxPitch = 89.0f;
};
