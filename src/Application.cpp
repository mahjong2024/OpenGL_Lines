#include "opengl_lines/Camera.h"
#include "opengl_lines/Renderer.h"
#include "opengl_lines/LineMesh.h"
#include "opengl_lines/Math3D.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <cmath>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace ogl_lines {

namespace {

std::string resolveShaderDirectory() {
    const std::filesystem::path current = std::filesystem::current_path();
    const std::filesystem::path localShaders = current / "shaders";

    if (std::filesystem::exists(localShaders)) {
        return localShaders.string();
    }

    throw std::runtime_error("Unable to locate shaders directory next to the executable.");
}

}  // namespace

int runApplication() {
    if (glfwInit() == GLFW_FALSE) {
        throw std::runtime_error("Failed to initialize GLFW.");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "OpenGL Lines", nullptr, nullptr);
    if (window == nullptr) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window.");
    }

    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        glfwDestroyWindow(window);
        glfwTerminate();
        throw std::runtime_error("Failed to initialize GLEW.");
    }

    Renderer renderer;
    renderer.initialize(resolveShaderDirectory());
    renderer.resize(1280, 720);

    const std::vector<std::vector<Vec3>> localPolylines = {
        {
            {-2.8F, -1.0F, -0.4F},
            {-1.2F, 0.4F, 0.8F},
            {0.4F, -0.6F, 0.3F},
            {2.0F, 1.2F, -0.7F},
        },
        {
            {-2.5F, 1.1F, 0.9F},
            {-0.8F, 0.2F, -0.2F},
            {1.1F, 1.4F, 0.6F},
            {2.6F, -1.2F, -0.5F},
        },
    };

    const Camera camera{
        {0.0F, 1.0F, 6.0F},
        {0.0F, 0.0F, 0.0F},
        {0.0F, 1.0F, 0.0F}
    };

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        renderer.resize(width, height);

        const float time = static_cast<float>(glfwGetTime());
        const Mat4 model = multiply(
            rotationYMatrix(time * 0.8F),
            multiply(rotationXMatrix(time * 0.35F), rotationZMatrix(time * 0.2F))
        );
        const Mat4 view = camera.viewMatrix();
        const float aspect = (height == 0) ? 1.0F : static_cast<float>(width) / static_cast<float>(height);
        const Mat4 projection = orthographicMatrix(-4.0F * aspect, 4.0F * aspect, -4.0F, 4.0F, 0.1F, 20.0F);
        const Mat4 viewProjection = multiply(projection, view);

        const LineMesh mesh = buildBatchedLineMesh(
            localPolylines,
            LineStyle{0.22F, LineCap::Square},
            camera,
            model
        );
        renderer.render(mesh, viewProjection);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

}
