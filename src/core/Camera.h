#pragma once
#define _USE_MATH_DEFINES
#include <cmath>
#include "GLCompat.h"
#include <GLFW/glfw3.h>

class Camera {
private:
    float x, y, z;
    float yaw, pitch;
    float speed;
    float mouseSensitivity;

public:
    Camera(float startX = 0.0f, float startY = 0.0f, float startZ = 0.0f);

    void processInput(GLFWwindow* window, float deltaTime);
    void processMouseMovement(float xoffset, float yoffset);
    void applyView();

    void setPosition(float newX, float newY, float newZ);
    void setOrientation(float newYaw, float newPitch);
    float getX() const { return x; }
    float getY() const { return y; }
    float getZ() const { return z; }
};
