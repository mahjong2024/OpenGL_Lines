#pragma once

#include <array>
#include <cmath>
#include <stdexcept>

namespace ogl_lines {

struct Vec3 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};

struct Vec4 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float w = 0.0F;
};

struct Mat4 {
    std::array<float, 16> data{
        1.0F, 0.0F, 0.0F, 0.0F,
        0.0F, 1.0F, 0.0F, 0.0F,
        0.0F, 0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 0.0F, 1.0F
    };
};

inline Vec3 operator+(const Vec3& lhs, const Vec3& rhs) {
    return {lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
}

inline Vec3 operator-(const Vec3& lhs, const Vec3& rhs) {
    return {lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
}

inline Vec3 operator*(const Vec3& value, float scalar) {
    return {value.x * scalar, value.y * scalar, value.z * scalar};
}

inline Vec3 operator/(const Vec3& value, float scalar) {
    return {value.x / scalar, value.y / scalar, value.z / scalar};
}

inline float dot(const Vec3& lhs, const Vec3& rhs) {
    return (lhs.x * rhs.x) + (lhs.y * rhs.y) + (lhs.z * rhs.z);
}

inline Vec3 cross(const Vec3& lhs, const Vec3& rhs) {
    return {
        (lhs.y * rhs.z) - (lhs.z * rhs.y),
        (lhs.z * rhs.x) - (lhs.x * rhs.z),
        (lhs.x * rhs.y) - (lhs.y * rhs.x)
    };
}

inline float length(const Vec3& value) {
    return std::sqrt(dot(value, value));
}

inline Vec3 normalize(const Vec3& value) {
    const float valueLength = length(value);
    if (valueLength == 0.0F) {
        throw std::invalid_argument("Cannot normalize zero-length vector.");
    }

    return value / valueLength;
}

inline Mat4 identityMatrix() {
    return {};
}

inline Mat4 multiply(const Mat4& lhs, const Mat4& rhs) {
    Mat4 result{};

    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            result.data[static_cast<std::size_t>(column * 4 + row)] =
                (lhs.data[static_cast<std::size_t>(0 * 4 + row)] * rhs.data[static_cast<std::size_t>(column * 4 + 0)]) +
                (lhs.data[static_cast<std::size_t>(1 * 4 + row)] * rhs.data[static_cast<std::size_t>(column * 4 + 1)]) +
                (lhs.data[static_cast<std::size_t>(2 * 4 + row)] * rhs.data[static_cast<std::size_t>(column * 4 + 2)]) +
                (lhs.data[static_cast<std::size_t>(3 * 4 + row)] * rhs.data[static_cast<std::size_t>(column * 4 + 3)]);
        }
    }

    return result;
}

inline Vec4 multiply(const Mat4& matrix, const Vec4& value) {
    return {
        (matrix.data[0] * value.x) + (matrix.data[4] * value.y) + (matrix.data[8] * value.z) + (matrix.data[12] * value.w),
        (matrix.data[1] * value.x) + (matrix.data[5] * value.y) + (matrix.data[9] * value.z) + (matrix.data[13] * value.w),
        (matrix.data[2] * value.x) + (matrix.data[6] * value.y) + (matrix.data[10] * value.z) + (matrix.data[14] * value.w),
        (matrix.data[3] * value.x) + (matrix.data[7] * value.y) + (matrix.data[11] * value.z) + (matrix.data[15] * value.w)
    };
}

inline Vec3 transformPoint(const Mat4& matrix, const Vec3& point) {
    const Vec4 transformed = multiply(matrix, Vec4{point.x, point.y, point.z, 1.0F});
    if (transformed.w == 0.0F) {
        return {transformed.x, transformed.y, transformed.z};
    }

    return {transformed.x / transformed.w, transformed.y / transformed.w, transformed.z / transformed.w};
}

inline Vec3 transformDirection(const Mat4& matrix, const Vec3& direction) {
    const Vec4 transformed = multiply(matrix, Vec4{direction.x, direction.y, direction.z, 0.0F});
    return {transformed.x, transformed.y, transformed.z};
}

inline Mat4 translationMatrix(const Vec3& offset) {
    Mat4 result = identityMatrix();
    result.data[12] = offset.x;
    result.data[13] = offset.y;
    result.data[14] = offset.z;
    return result;
}

inline Mat4 rotationXMatrix(float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    Mat4 result = identityMatrix();
    result.data[5] = c;
    result.data[6] = s;
    result.data[9] = -s;
    result.data[10] = c;
    return result;
}

inline Mat4 rotationYMatrix(float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    Mat4 result = identityMatrix();
    result.data[0] = c;
    result.data[2] = -s;
    result.data[8] = s;
    result.data[10] = c;
    return result;
}

inline Mat4 rotationZMatrix(float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    Mat4 result = identityMatrix();
    result.data[0] = c;
    result.data[1] = s;
    result.data[4] = -s;
    result.data[5] = c;
    return result;
}

inline Mat4 orthographicMatrix(float left, float right, float bottom, float top, float nearPlane, float farPlane) {
    Mat4 result{};
    result.data = {
        2.0F / (right - left), 0.0F, 0.0F, 0.0F,
        0.0F, 2.0F / (top - bottom), 0.0F, 0.0F,
        0.0F, 0.0F, -2.0F / (farPlane - nearPlane), 0.0F,
        -((right + left) / (right - left)),
        -((top + bottom) / (top - bottom)),
        -((farPlane + nearPlane) / (farPlane - nearPlane)),
        1.0F
    };
    return result;
}

inline Mat4 lookAtMatrix(const Vec3& eye, const Vec3& target, const Vec3& up) {
    const Vec3 forward = normalize(target - eye);
    const Vec3 right = normalize(cross(forward, up));
    const Vec3 cameraUp = cross(right, forward);

    Mat4 result{};
    result.data = {
        right.x, cameraUp.x, -forward.x, 0.0F,
        right.y, cameraUp.y, -forward.y, 0.0F,
        right.z, cameraUp.z, -forward.z, 0.0F,
        -dot(right, eye), -dot(cameraUp, eye), dot(forward, eye), 1.0F
    };
    return result;
}

}
