#include "Assets.h"
#include "GLCompat.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
#ifndef _WIN32
#include <unistd.h>
#endif

#include "stb_image.h"
#include "stb_image_resize2.h"

static bool fileExists(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

static std::string executableDir() {
#ifdef _WIN32
    char buf[MAX_PATH] = { 0 };
    DWORD len = GetModuleFileNameA(NULL, buf, MAX_PATH);
    std::string p(buf, len);
#else
    char buf[4096] = { 0 };
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    std::string p = len > 0 ? std::string(buf, (size_t)len) : std::string();
#endif
    size_t slash = p.find_last_of("\\/");
    return slash == std::string::npos ? std::string() : p.substr(0, slash + 1);
}

std::string findAsset(const std::string& rel) {
    static const char* prefixes[] = { "", "../", "../../", "../../../", "../../../../" };
    for (const char* pre : prefixes) {
        std::string candidate = std::string(pre) + rel;
        if (fileExists(candidate)) return candidate;
    }
    const std::string exeDir = executableDir();
    if (!exeDir.empty()) {
        for (const char* pre : prefixes) {
            std::string candidate = exeDir + pre + rel;
            if (fileExists(candidate)) return candidate;
        }
    }
    return std::string();
}

static bool hasExtension(const char* name) {
    const char* ext = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
    return ext && std::strstr(ext, name) != nullptr;
}

unsigned int loadTexture(const std::string& rel, float gain, int maxSize) {
    const std::string path = findAsset(rel);
    if (path.empty()) {
        std::cout << "Texture not found: " << rel << std::endl;
        return 0;
    }

    int w = 0, h = 0, comp = 0;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &comp, 0);
    if (!data) {
        std::cout << "Texture load failed: " << path << std::endl;
        return 0;
    }

    std::vector<unsigned char> pixels(data, data + (size_t)w * h * comp);
    stbi_image_free(data);

    // zmniejszenie bardzo dużych obrazów (wood.jpg ma 5824 px)
    if (std::max(w, h) > maxSize) {
        float s = (float)maxSize / (float)std::max(w, h);
        int nw = std::max(1, (int)(w * s)), nh = std::max(1, (int)(h * s));
        std::vector<unsigned char> resized((size_t)nw * nh * comp);
        stbir_resize_uint8_linear(pixels.data(), w, h, w * comp, resized.data(), nw, nh, nw * comp,
                                  (stbir_pixel_layout)comp);
        pixels.swap(resized);
        w = nw;
        h = nh;
    }

    if (gain != 1.0f) {
        for (unsigned char& c : pixels) c = (unsigned char)std::min(255.0f, c * gain);
    }

    GLenum format = GL_RGB;
    if (comp == 1) format = GL_LUMINANCE;
    else if (comp == 2) format = GL_LUMINANCE_ALPHA;
    else if (comp == 4) format = GL_RGBA;

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);   // OpenGL 1.4+
    if (hasExtension("GL_EXT_texture_filter_anisotropic")) {
        GLfloat maxAniso = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(8.0f, maxAniso));
    }
    glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout << "Texture loaded: " << path << " (" << w << "x" << h << ")" << std::endl;
    return tex;
}
