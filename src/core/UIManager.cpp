#include "UIManager.h"
#include <iostream>
#include <fstream>
#include "stb_image.h"
#include "Assets.h"

UIManager::UIManager() : showHelp(true), guiTexture(0) {
    std::cout << "UIManager initialized" << std::endl;

    // Próbuj załadować obraz GUI (szukany w katalogu roboczym i katalogach nadrzędnych)
    std::string path = findAsset("src/core/gui_help.png");

    int width, height, channels;
    stbi_set_flip_vertically_on_load(0);
    unsigned char* data = path.empty() ? nullptr : stbi_load(path.c_str(), &width, &height, &channels, 0);

    if (data) {
        std::cout << "GUI image loaded: " << width << "x" << height << std::endl;

        glGenTextures(1, &guiTexture);
        glBindTexture(GL_TEXTURE_2D, guiTexture);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        if (channels == 4) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        }
        else if (channels == 3) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        }
        else {
            // Konwertuj grayscale na RGB
            unsigned char* rgbData = new unsigned char[width * height * 3];
            for (int i = 0; i < width * height; i++) {
                rgbData[i * 3] = data[i];
                rgbData[i * 3 + 1] = data[i];
                rgbData[i * 3 + 2] = data[i];
            }
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, rgbData);
            delete[] rgbData;
        }

        stbi_image_free(data);
        std::cout << "GUI texture created successfully" << std::endl;
    }
    else {
        std::cout << "Could not load GUI image - will use fallback" << std::endl;
        guiTexture = 0;
    }
}

UIManager::~UIManager() {
    if (guiTexture != 0) {
        glDeleteTextures(1, &guiTexture);
    }
}

bool UIManager::fileExists(const std::string& path) {
    std::ifstream file(path);
    return file.good();
}

unsigned int UIManager::loadTexture(const std::string& path) {
    return 0;
}

void UIManager::renderHelpOverlay() {
    if (!showHelp) return;

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    float screenWidth = (float)viewport[2];
    float screenHeight = (float)viewport[3];

    // Zapisz stany OpenGL
    GLboolean depthTest = glIsEnabled(GL_DEPTH_TEST);
    GLboolean blend = glIsEnabled(GL_BLEND);
    GLboolean lighting = glIsEnabled(GL_LIGHTING);
    GLboolean texture2D = glIsEnabled(GL_TEXTURE_2D);

    glDisable(GL_LIGHTING);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, screenWidth, screenHeight, 0, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (guiTexture != 0) {
        // Renderuj teksturę GUI
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, guiTexture);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

        float scale = 0.6f;
        float guiWidth = 400.0f * scale;
        float guiHeight = 600.0f * scale;
        float x = 50.0f;
        float y = 50.0f;

        // prostokąt panelu jako dwa trójkąty
        glBegin(GL_TRIANGLES);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(x, y);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(x + guiWidth, y);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(x + guiWidth, y + guiHeight);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(x, y);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(x + guiWidth, y + guiHeight);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(x, y + guiHeight);
        glEnd();

        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    }
    else {
        // Fallback - niebieski prostokąt
        glColor4f(0.0f, 0.5f, 1.0f, 0.8f);

        float guiWidth = 240.0f;
        float guiHeight = 360.0f;
        float x = 50.0f;
        float y = 50.0f;

        glBegin(GL_TRIANGLES);
        glVertex2f(x, y);
        glVertex2f(x + guiWidth, y);
        glVertex2f(x + guiWidth, y + guiHeight);
        glVertex2f(x, y);
        glVertex2f(x + guiWidth, y + guiHeight);
        glVertex2f(x, y + guiHeight);
        glEnd();
    }

    // Przywróć macierze
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    // Przywróć stany OpenGL
    if (depthTest) glEnable(GL_DEPTH_TEST);
    if (!blend) glDisable(GL_BLEND);
    if (lighting) glEnable(GL_LIGHTING);
    if (texture2D) glEnable(GL_TEXTURE_2D);
}

void UIManager::toggleHelp() {
    showHelp = !showHelp;
    std::cout << "Help " << (showHelp ? "shown" : "hidden") << std::endl;
}

bool UIManager::isHelpVisible() const {
    return showHelp;
}

void UIManager::hideHelp() {
    showHelp = false;
}

void UIManager::showHelpPanel() {
    showHelp = true;
}
