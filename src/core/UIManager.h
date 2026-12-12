#ifndef UIMANAGER_H
#define UIMANAGER_H

#include "GLCompat.h"
#include <GLFW/glfw3.h>
#include <string>
#include <vector>

class UIManager {
private:
    bool showHelp;
    unsigned int guiTexture;

    unsigned int loadTexture(const std::string& path);
    bool fileExists(const std::string& path);

public:
    UIManager();
    ~UIManager();

    void renderHelpOverlay();
    void toggleHelp();
    bool isHelpVisible() const;
    void hideHelp();
    void showHelpPanel();
};

#endif
