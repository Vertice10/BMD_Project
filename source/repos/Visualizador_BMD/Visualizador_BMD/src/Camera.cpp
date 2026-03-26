#include "Camera.h"
#include <algorithm>

Camera::Camera()
    : m_Position(0.0f, 100.0f, 300.0f)
    , m_Target(0.0f, 50.0f, 0.0f)
    , m_Up(0.0f, 1.0f, 0.0f)
    , m_Distance(300.0f)
    , m_Yaw(0.0f)
    , m_Pitch(20.0f)
{
    UpdatePosition();
}

void Camera::SetPosition(const glm::vec3& position) {
    m_Position = position;
    
    // Calculate distance, yaw, pitch from position relative to target
    glm::vec3 offset = m_Position - m_Target;
    m_Distance = glm::length(offset);
    
    if (m_Distance > 0.001f) {
        glm::vec3 dir = offset / m_Distance;
        m_Pitch = glm::degrees(asin(dir.y));
        m_Yaw = glm::degrees(atan2(dir.x, dir.z));
    }
}

void Camera::SetTarget(const glm::vec3& target) {
    m_Target = target;
    UpdatePosition();
}

void Camera::Rotate(float deltaX, float deltaY) {
    m_Yaw += deltaX;
    m_Pitch -= deltaY;
    
    // Clamp pitch
    m_Pitch = std::clamp(m_Pitch, m_MinPitch, m_MaxPitch);
    
    // Wrap yaw
    if (m_Yaw > 360.0f) m_Yaw -= 360.0f;
    if (m_Yaw < -360.0f) m_Yaw += 360.0f;
    
    UpdatePosition();
}

void Camera::Pan(float deltaX, float deltaY) {
    // Calculate right and up vectors
    glm::vec3 forward = glm::normalize(m_Target - m_Position);
    glm::vec3 right = glm::normalize(glm::cross(forward, m_Up));
    glm::vec3 up = glm::normalize(glm::cross(right, forward));
    
    // Scale pan by distance for consistent feel
    float scale = m_Distance * 0.002f;
    glm::vec3 pan = right * deltaX * scale + up * deltaY * scale;
    
    m_Target += pan;
    UpdatePosition();
}

void Camera::Zoom(float delta) {
    m_Distance -= delta;
    m_Distance = std::clamp(m_Distance, m_MinDistance, m_MaxDistance);
    UpdatePosition();
}

glm::mat4 Camera::GetViewMatrix() const {
    return glm::lookAt(m_Position, m_Target, m_Up);
}

void Camera::UpdatePosition() {
    float pitchRad = glm::radians(m_Pitch);
    float yawRad = glm::radians(m_Yaw);
    
    m_Position.x = m_Target.x + m_Distance * cos(pitchRad) * sin(yawRad);
    m_Position.y = m_Target.y + m_Distance * sin(pitchRad);
    m_Position.z = m_Target.z + m_Distance * cos(pitchRad) * cos(yawRad);
}
