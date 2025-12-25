#include "Camera.h"

Camera::Camera(glm::vec3 position, glm::vec3 up) 
    : front(glm::vec3(0.0f, 0.0f, -1.0f)), movementSpeed(25.0f), 
      mouseSensitivity(0.1f), yaw(-90.0f), pitch(-15.0f) {
    this->position = position;
    this->worldUp = up;
    updateCameraVectors();
}

glm::mat4 Camera::getViewMatrix() {
    return glm::lookAt(position, position + front, up);
}

void Camera::processKeyboard(int direction, float deltaTime) {
    float velocity = movementSpeed * deltaTime;
    if (direction == 0) // Forward
        position += front * velocity;
    if (direction == 1) // Backward
        position -= front * velocity;
    if (direction == 2) // Left
        position -= right * velocity;
    if (direction == 3) // Right
        position += right * velocity;
}

void Camera::processMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;
    
    yaw += xoffset;
    pitch += yoffset;
    
    if (constrainPitch) {
        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;
    }
    
    updateCameraVectors();
}

void Camera::updateCameraVectors() {
    glm::vec3 front_;
    front_.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front_.y = sin(glm::radians(pitch));
    front_.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    front = glm::normalize(front_);
    right = glm::normalize(glm::cross(front, worldUp));
    up = glm::normalize(glm::cross(right, front));
}

