#include <exception>
#include <iostream>

namespace ogl_lines {
int runApplication();
}

int main() {
    try {
        return ogl_lines::runApplication();
    } catch (const std::exception& error) {
        std::cerr << "Application error: " << error.what() << '\n';
        return 1;
    }
}
