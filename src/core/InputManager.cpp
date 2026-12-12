#include "InputManager.h"
#include <iostream>

InputManager::InputManager(Camera* cam, UIManager* ui)
    : camera(cam), uiManager(ui), viewMode(true), firstMouse(true), lastX(960.0f), lastY(540.0f) {
    std::cout << "InputManager initialized" << std::endl;
}

InputManager::~InputManager() {
    std::cout << "InputManager destroyed" << std::endl;
}

void InputManager::processInput(GLFWwindow* window, float deltaTime) {
    // F11 - przełączanie fullscreen/windowed
    static bool f11Pressed = false;
    static bool isFullscreen = true; // startujemy w fullscreen
    static int windowedWidth = 1200;
    static int windowedHeight = 800;
    static int windowedPosX = 100;
    static int windowedPosY = 100;

    if (glfwGetKey(window, GLFW_KEY_F11) == GLFW_PRESS && !f11Pressed) {
        f11Pressed = true;
        if (isFullscreen) {
            // Wyjście z pełnego ekranu
            glfwSetWindowMonitor(window, NULL, windowedPosX, windowedPosY, windowedWidth, windowedHeight, 0);
            isFullscreen = false;
            std::cout << "Switched to windowed mode" << std::endl;
        }
        else {
            // Wejście w pełny ekran
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            const GLFWvidmode* mode = glfwGetVideoMode(monitor);
            glfwGetWindowPos(window, &windowedPosX, &windowedPosY);
            glfwGetWindowSize(window, &windowedWidth, &windowedHeight);
            glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
            isFullscreen = true;
            std::cout << "Switched to fullscreen mode" << std::endl;
        }
    }

    if (glfwGetKey(window, GLFW_KEY_F11) == GLFW_RELEASE) {
        f11Pressed = false;
    }

    // ESC + SHIFT - zamknij aplikację
    static bool escShiftPressed = false;

    bool escPressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    bool shiftPressed = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

    if (escPressed && shiftPressed && !escShiftPressed) {
        escShiftPressed = true;
        std::cout << "ESC+SHIFT pressed - Exiting application..." << std::endl;
        glfwSetWindowShouldClose(window, true);
        return;
    }

    if (!escPressed || !shiftPressed) {
        escShiftPressed = false;
    }

    // STRZAŁKI UP+DOWN - TOGGLE POMOCY (JEDYNA METODA)
    static bool arrowsPressed = false;
    bool upPressed = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
    bool downPressed = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;

    if (upPressed && downPressed && !arrowsPressed) {
        arrowsPressed = true;
        uiManager->toggleHelp();
        std::cout << "UP+DOWN pressed - Help toggled" << std::endl;
    }

    if (!upPressed && !downPressed && arrowsPressed) {
        arrowsPressed = false;
        std::cout << "UP+DOWN released - Ready for next toggle" << std::endl;
    }

    // ESC (bez SHIFT) - wyjdź z trybu przeglądania
    static bool escOnlyPressed = false;
    if (escPressed && !shiftPressed && !escOnlyPressed) {
        escOnlyPressed = true;
        if (viewMode) {
            viewMode = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            std::cout << "ESC pressed - View mode OFF" << std::endl;
        }
    }

    if (!escPressed) {
        escOnlyPressed = false;
    }

    if (viewMode && camera) {
        camera->processInput(window, deltaTime);
    }
}

void InputManager::mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (!viewMode || !camera) return;

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    camera->processMouseMovement(xoffset, yoffset);
}

void InputManager::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (!viewMode && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        viewMode = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        firstMouse = true;
        std::cout << "Click - View mode ON" << std::endl;
    }
}

bool InputManager::isInViewMode() const {
    return viewMode;
}

void InputManager::setViewMode(bool mode) {
    viewMode = mode;
}
