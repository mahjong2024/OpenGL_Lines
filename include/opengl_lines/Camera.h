#pragma once

#include "opengl_lines/Math3D.h"

namespace ogl_lines {

struct Camera {
    Vec3 position{0.0F, 0.0F, 5.0F};
    Vec3 target{0.0F, 0.0F, 0.0F};
    Vec3 up{0.0F, 1.0F, 0.0F};

    Vec3 forward() const {
        return normalize(target - position);
    }

    Vec3 right() const {
        return normalize(cross(forward(), up));
    }

    Vec3 actualUp() const {
        return normalize(cross(right(), forward()));
    }

    Mat4 viewMatrix() const {
        return lookAtMatrix(position, target, up);
    }
};

}
