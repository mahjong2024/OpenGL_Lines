#pragma once

#include "opengl_lines/Camera.h"
#include "opengl_lines/Math3D.h"

#include <cstdint>
#include <vector>

namespace ogl_lines {

struct LineVertex {
    Vec3 position;
    float side = 0.0F;
};

struct LineMesh {
    std::vector<LineVertex> vertices;
    std::vector<std::uint32_t> indices;
};

enum class LineCap {
    Butt,
    Square,
};

struct LineStyle {
    float width = 1.0F;
    LineCap cap = LineCap::Butt;
};

LineMesh buildLineQuad(const Vec3& start, const Vec3& end, float width, const Camera& camera, const Mat4& model = identityMatrix());
LineMesh buildLineQuad(const Vec3& start, const Vec3& end, const LineStyle& style, const Camera& camera, const Mat4& model = identityMatrix());
LineMesh buildPolylineMesh(const std::vector<Vec3>& points, const LineStyle& style, const Camera& camera, const Mat4& model = identityMatrix());
LineMesh buildBatchedLineMesh(const std::vector<std::vector<Vec3>>& polylines, const LineStyle& style, const Camera& camera, const Mat4& model = identityMatrix());
float lineLength(const Vec3& start, const Vec3& end);

}
