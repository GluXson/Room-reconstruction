#include "Camera.h"

Camera::Camera(float startX, float startY, float startZ)
    : x(startX), y(startY), z(startZ), yaw(-90.0f), pitch(0.0f),
    speed(2.5f), mouseSensitivity(0.1f) {
}

void Camera::processInput(GLFWwindow* window, float deltaTime) {
    float velocity = speed * deltaTime;
    float yawRad = yaw * M_PI / 180.0f;

    // Prawidłowe obliczenia kierunków dla OpenGL
    float forwardX = -sin(yawRad);  // Kierunek do przodu kamery
    float forwardZ = -cos(yawRad);

    float rightX = cos(yawRad);     // Kierunek w prawo kamery
    float rightZ = -sin(yawRad);

    // W - ruch do przodu względem kierunku kamery
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        x += forwardX * velocity;
        z += forwardZ * velocity;
    }

    // S - ruch do tyłu względem kierunku kamery  
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        x -= forwardX * velocity;
        z -= forwardZ * velocity;
    }

    // A - ruch w lewo względem kierunku kamery
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        x -= rightX * velocity;
        z -= rightZ * velocity;
    }

    // D - ruch w prawo względem kierunku kamery
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        x += rightX * velocity;
        z += rightZ * velocity;
    }

    // SPACJA - ruch w górę (zawsze pionowo)
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        y += velocity;
    }

    // SHIFT - ruch w dół (zawsze pionowo)
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
        y -= velocity;
    }
}

void Camera::processMouseMovement(float xoffset, float yoffset) {
    yaw -= xoffset * mouseSensitivity; 
    pitch += yoffset * mouseSensitivity;

    // Ograniczenie pitch
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
}

void Camera::applyView() {
    glLoadIdentity();
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
    glTranslatef(-x, -y, -z);
}

void Camera::setPosition(float newX, float newY, float newZ) {
    x = newX;
    y = newY;
    z = newZ;
}

void Camera::setOrientation(float newYaw, float newPitch) {
    yaw = newYaw;
    pitch = newPitch;
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
}
