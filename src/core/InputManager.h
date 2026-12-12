#ifndef INPUTMANAGER_H
#define INPUTMANAGER_H

#include "GLCompat.h"
#include <GLFW/glfw3.h>
#include "Camera.h"
#include "UIManager.h"

class InputManager {
private:
    bool viewMode;
    bool firstMouse;
    float lastX, lastY;
    Camera* camera;
    UIManager* uiManager;
    
public:
    InputManager(Camera* cam, UIManager* ui);
    ~InputManager();
    
    void processInput(GLFWwindow* window, float deltaTime);
    void mouseCallback(GLFWwindow* window, double xpos, double ypos);
    void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    
    bool isInViewMode() const;
    void setViewMode(bool mode);
};

#endif
