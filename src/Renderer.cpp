#include "opengl_lines/Renderer.h"

#include "opengl_lines/GaussianTexture.h"
#include "opengl_lines/ShaderProgram.h"

#include <GL/glew.h>

#include <stdexcept>
#include <string>

namespace ogl_lines {

Renderer::Renderer() = default;

Renderer::~Renderer() {
    if (gaussianTexture_ != 0) {
        glDeleteTextures(1, &gaussianTexture_);
    }

    if (ebo_ != 0) {
        glDeleteBuffers(1, &ebo_);
    }

    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
    }

    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
    }

    if (program_ != 0) {
        glDeleteProgram(program_);
    }
}

bool Renderer::initialize(const std::string& shaderDirectory) {
    const auto gaussianAlpha = buildGaussianAlphaLut({});

    program_ = buildShaderProgram(
        shaderDirectory + "/line.vert",
        shaderDirectory + "/line.frag"
    );

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);
    glGenTextures(1, &gaussianTexture_);

    glBindTexture(GL_TEXTURE_2D, gaussianTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_R32F,
        static_cast<int>(gaussianAlpha.size()),
        1,
        0,
        GL_RED,
        GL_FLOAT,
        gaussianAlpha.data()
    );

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), reinterpret_cast<void*>(offsetof(LineVertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(LineVertex), reinterpret_cast<void*>(offsetof(LineVertex, side)));

    glBindVertexArray(0);

    return true;
}

void Renderer::resize(int width, int height) {
    viewportWidth_ = width;
    viewportHeight_ = height;
    glViewport(0, 0, width, height);
}

void Renderer::render(const LineMesh& mesh, const Mat4& viewProjection) {
    glClearColor(0.08F, 0.10F, 0.13F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(program_);
    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(LineVertex)),
        mesh.vertices.data(),
        GL_DYNAMIC_DRAW
    );

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(std::uint32_t)),
        mesh.indices.data(),
        GL_DYNAMIC_DRAW
    );

    const int viewProjectionLocation = glGetUniformLocation(program_, "u_viewProjection");
    const int colorLocation = glGetUniformLocation(program_, "u_color");
    const int textureLocation = glGetUniformLocation(program_, "u_gaussianTexture");

    glUniformMatrix4fv(viewProjectionLocation, 1, GL_FALSE, viewProjection.data.data());
    glUniform4f(colorLocation, 0.38F, 0.79F, 0.97F, 1.0F);
    glUniform1i(textureLocation, 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gaussianTexture_);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(mesh.indices.size()),
        GL_UNSIGNED_INT,
        nullptr
    );

    glBindVertexArray(0);
}

}
