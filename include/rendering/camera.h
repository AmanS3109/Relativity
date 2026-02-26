#pragma once
#include <cmath>
#include <algorithm>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// =============================================================================
// Camera System — FPS + Orbit modes
// =============================================================================

namespace rendering {

enum class CameraMode {
    FPS,      // Free-look WASD camera
    ORBIT     // Rotate around target point
};

class Camera {
public:
    // Camera state
    glm::vec3 position = glm::vec3(0.0f, 5.0f, 20.0f);
    glm::vec3 front    = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 up       = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 right    = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 worldUp  = glm::vec3(0.0f, 1.0f, 0.0f);

    // Euler angles
    float yaw   = -90.0f;
    float pitch = -15.0f;

    // Settings
    float moveSpeed    = 10.0f;
    float mouseSens    = 0.03f;
    float zoom         = 45.0f;
    CameraMode mode    = CameraMode::ORBIT;

    // Orbit mode
    glm::vec3 orbitTarget = glm::vec3(0.0f);
    float orbitDistance    = 20.0f;
    float orbitYaw        = 45.0f;
    float orbitPitch      = 30.0f;

    Camera() { updateVectors(); }

    glm::mat4 getViewMatrix() const {
        if (mode == CameraMode::ORBIT) {
            return glm::lookAt(position, orbitTarget, worldUp);
        }
        return glm::lookAt(position, position + front, up);
    }

    glm::mat4 getProjectionMatrix(float aspectRatio) const {
        return glm::perspective(glm::radians(zoom), aspectRatio, 0.01f, 10000.0f);
    }

    // Process keyboard input
    void processKeyboard(int direction, float deltaTime) {
        float velocity = moveSpeed * deltaTime;
        if (mode == CameraMode::FPS) {
            if (direction == 0) position += front * velocity;    // W / Forward
            if (direction == 1) position -= front * velocity;    // S / Backward
            if (direction == 2) position -= right * velocity;    // A / Left
            if (direction == 3) position += right * velocity;    // D / Right
            if (direction == 4) position += worldUp * velocity;  // Space / Up
            if (direction == 5) position -= worldUp * velocity;  // Ctrl / Down
        } else {
            if (direction == 0) orbitDistance -= velocity;
            if (direction == 1) orbitDistance += velocity;
            orbitDistance = std::max(1.0f, orbitDistance);
            updateOrbit();
        }
    }

    // Process mouse movement
    void processMouseMovement(float xoffset, float yoffset) {
        xoffset *= mouseSens;
        yoffset *= mouseSens;

        if (mode == CameraMode::FPS) {
            yaw   += xoffset;
            pitch += yoffset;
            pitch = std::clamp(pitch, -89.0f, 89.0f);
            updateVectors();
        } else {
            orbitYaw   += xoffset;
            orbitPitch += yoffset;
            orbitPitch = std::clamp(orbitPitch, -89.0f, 89.0f);
            updateOrbit();
        }
    }

    // Process scroll
    void processScroll(float yoffset) {
        if (mode == CameraMode::ORBIT) {
            orbitDistance -= yoffset * 2.0f;
            orbitDistance = std::max(1.0f, orbitDistance);
            updateOrbit();
        } else {
            zoom -= yoffset;
            zoom = std::clamp(zoom, 1.0f, 90.0f);
        }
    }

    // Set orbit target and distance
    void setOrbitTarget(const glm::vec3& target, float distance) {
        orbitTarget = target;
        orbitDistance = distance;
        updateOrbit();
    }

    // Toggle camera mode
    void toggleMode() {
        if (mode == CameraMode::FPS) {
            mode = CameraMode::ORBIT;
            updateOrbit();
        } else {
            mode = CameraMode::FPS;
            updateVectors();
        }
    }

private:
    void updateVectors() {
        glm::vec3 f;
        f.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        f.y = sin(glm::radians(pitch));
        f.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front = glm::normalize(f);
        right = glm::normalize(glm::cross(front, worldUp));
        up    = glm::normalize(glm::cross(right, front));
    }

    void updateOrbit() {
        float radYaw   = glm::radians(orbitYaw);
        float radPitch = glm::radians(orbitPitch);
        position.x = orbitTarget.x + orbitDistance * cos(radPitch) * cos(radYaw);
        position.y = orbitTarget.y + orbitDistance * sin(radPitch);
        position.z = orbitTarget.z + orbitDistance * cos(radPitch) * sin(radYaw);
        front = glm::normalize(orbitTarget - position);
        right = glm::normalize(glm::cross(front, worldUp));
        up    = glm::normalize(glm::cross(right, front));
    }
};

} // namespace rendering
