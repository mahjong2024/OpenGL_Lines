cmake_minimum_required(VERSION 3.20)

project(OpenGLLines VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OPENGL_LINES_BUILD_APP "Build the OpenGL demo application" ON)
option(OPENGL_LINES_BUILD_TESTS "Build unit tests" ON)

add_library(opengl_lines_core
    src/GaussianTexture.cpp
    src/LineMesh.cpp
)

target_include_directories(opengl_lines_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(OPENGL_LINES_BUILD_TESTS)
    enable_testing()

    add_executable(opengl_lines_tests
        tests/test_main.cpp
    )

    target_link_libraries(opengl_lines_tests
        PRIVATE
            opengl_lines_core
    )

    add_test(NAME opengl_lines_tests COMMAND opengl_lines_tests)
endif()

if(OPENGL_LINES_BUILD_APP)
    find_package(OpenGL REQUIRED)
    find_package(glfw3 QUIET)
    find_package(GLEW QUIET)

    if(NOT glfw3_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw/include/GLFW/glfw3.h" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw/lib/glfw3.lib")
        add_library(glfw_local STATIC IMPORTED)
        set_target_properties(glfw_local PROPERTIES
            IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw/lib/glfw3.lib"
            INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw/include"
        )
        set(glfw_target glfw_local)
        set(glfw3_FOUND TRUE)
    elseif(glfw3_FOUND)
        set(glfw_target glfw)
    endif()

    if(NOT GLEW_FOUND
       AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glew-2.3.1/include/GL/glew.h"
       AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glew-release-build/lib/Release/libglew32.lib")
        add_library(GLEW::GLEW STATIC IMPORTED)
        set_target_properties(GLEW::GLEW PROPERTIES
            IMPORTED_CONFIGURATIONS "Debug;Release"
            IMPORTED_LOCATION_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glew-release-build/lib/Debug/libglew32d.lib"
            IMPORTED_LOCATION_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glew-release-build/lib/Release/libglew32.lib"
            INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glew-2.3.1/include"
            INTERFACE_COMPILE_DEFINITIONS "GLEW_STATIC"
        )
        set(GLEW_FOUND TRUE)
    endif()

    if(glfw3_FOUND AND GLEW_FOUND)
        add_executable(opengl_lines_app
            src/Application.cpp
            src/GaussianTexture.cpp
            src/LineMesh.cpp
            src/Renderer.cpp
            src/ShaderProgram.cpp
            src/main.cpp
        )

        target_include_directories(opengl_lines_app
            PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/include
        )

        target_link_libraries(opengl_lines_app
            PRIVATE
                opengl_lines_core
                OpenGL::GL
                ${glfw_target}
                GLEW::GLEW
        )

        add_custom_command(TARGET opengl_lines_app POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/shaders
                $<TARGET_FILE_DIR:opengl_lines_app>/shaders
        )
    else()
        message(WARNING
            "glfw3 and/or GLEW were not found. "
            "The demo app target will be skipped, but core library and tests remain available."
        )
    endif()
endif()
