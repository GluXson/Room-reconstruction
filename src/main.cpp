#define _USE_MATH_DEFINES
#include <cmath>
#include <iostream>
#include "core/GLCompat.h"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include "objects/Room.h"
#include "core/Camera.h"
#include "core/InputManager.h"
#include "core/UIManager.h"
#include "core/Geometry.h"

// Globalne obiekty
// Kamera startuje przy otwartym narożniku pokoju, tak by od razu widać było całe wnętrze
Camera camera(-1.1f, 1.6f, 3.2f);
UIManager* uiManager = nullptr;
InputManager* inputManager = nullptr;

// Parametry rzutowania perspektywicznego
const double FOV_Y = 60.0;      // pionowy kąt widzenia [stopnie]
const double Z_NEAR = 0.05;     // 5 cm - można podejść blisko mebli bez obcinania
const double Z_FAR = 100.0;

// Macierz rzutowania z prawidłowymi proporcjami okna (wcześniej obraz był rozciągnięty 16:9)
void applyProjection(int width, int height) {
    if (width <= 0 || height <= 0) return;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double top = Z_NEAR * std::tan(FOV_Y * 0.5 * M_PI / 180.0);
    double right = top * (double)width / (double)height;
    glFrustum(-right, right, -top, top, Z_NEAR, Z_FAR);
    glMatrixMode(GL_MODELVIEW);
}

// Callback functions
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (inputManager) inputManager->mouseCallback(window, xpos, ypos);
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (inputManager) inputManager->mouseButtonCallback(window, button, action, mods);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    (void)window;
    applyProjection(width, height);
}

const unsigned int SCR_WIDTH = 1920;
const unsigned int SCR_HEIGHT = 1080;

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_SAMPLES, 4);         // wygładzanie krawędzi (MSAA)
    glfwWindowHint(GLFW_STENCIL_BITS, 8);    // bufor szablonu - widok za oknem
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Room Reconstruction", monitor, NULL);
    if (window == NULL) {
        // karta bez MSAA - próbujemy jeszcze raz bez wygładzania
        glfwWindowHint(GLFW_SAMPLES, 0);
        window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Room Reconstruction", monitor, NULL);
    }

    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    std::cout << "=== CHECKING OPENGL CONTEXT ===" << std::endl;
    const char* version = (const char*)glGetString(GL_VERSION);
    if (version) {
        std::cout << "OpenGL Version: " << version << std::endl;
    }
    else {
        std::cout << "CRITICAL: OpenGL context FAILED!" << std::endl;
        glfwTerminate();
        return -1;
    }

    const char* vendor = (const char*)glGetString(GL_VENDOR);
    const char* renderer = (const char*)glGetString(GL_RENDERER);
    if (vendor) std::cout << "Vendor: " << vendor << std::endl;
    if (renderer) std::cout << "Renderer: " << renderer << std::endl;

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    int fbWidth = 0, fbHeight = 0;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    applyProjection(fbWidth, fbHeight);

    GLenum setupError = glGetError();
    if (setupError != GL_NO_ERROR) {
        std::cout << "OpenGL error after basic setup: " << setupError << std::endl;
    }

    std::cout << "Resolution: " << fbWidth << "x" << fbHeight << std::endl;

    uiManager = new UIManager();
    inputManager = new InputManager(&camera, uiManager);

    // Pokój w tym samym miejscu co wcześniej (środek w punkcie 3, 0, 5)
    camera.setOrientation(-112.0f, -17.0f);
    const float roomX = 3.0f, roomY = 0.0f, roomZ = 5.0f;
    std::cout << "Room position: " << roomX << ", " << roomY << ", " << roomZ << std::endl;

    Room room(roomX, roomY, roomZ);
    float lastFrame = (float)glfwGetTime();
    bool firstFrame = true;

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        if (inputManager) inputManager->processInput(window, deltaTime);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClearStencil(0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        // Kamera, potem pokój (światła ustawiane są w Room::render po kamerze)
        camera.applyView();
        room.update(deltaTime);
        room.render();

        if (uiManager) uiManager->renderHelpOverlay();

        if (firstFrame) {   // geometria została właśnie zbudowana (display listy)
            std::cout << "Scene built from " << geo::triangleCount << " triangles (grid step "
                      << geo::gridStep * 100.0f << " cm)" << std::endl;
            firstFrame = false;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    delete uiManager;
    delete inputManager;

    glfwTerminate();
    return 0;
}
