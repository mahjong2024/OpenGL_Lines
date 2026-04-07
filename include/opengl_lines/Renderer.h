#pragma once

#include "opengl_lines/LineMesh.h"
#include "opengl_lines/Math3D.h"

#include <string>

namespace ogl_lines {

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initialize(const std::string& shaderDirectory);
    void resize(int width, int height);
    void render(const LineMesh& mesh, const Mat4& viewProjection);

private:
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    unsigned int ebo_ = 0;
    unsigned int program_ = 0;
    unsigned int gaussianTexture_ = 0;
    int viewportWidth_ = 1280;
    int viewportHeight_ = 720;
};

}
