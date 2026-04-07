#include "opengl_lines/LineMesh.h"

#include <cmath>
#include <stdexcept>

namespace ogl_lines {

namespace {

void appendMesh(LineMesh& target, const LineMesh& source) {
    const std::uint32_t baseIndex = static_cast<std::uint32_t>(target.vertices.size());
    target.vertices.insert(target.vertices.end(), source.vertices.begin(), source.vertices.end());

    for (std::uint32_t index : source.indices) {
        target.indices.push_back(baseIndex + index);
    }
}

Vec3 fallbackExpansionAxis(const Vec3& tangent, const Camera& camera) {
    const Vec3 upCandidate = cross(camera.actualUp(), tangent);
    if (length(upCandidate) > 1.0e-4F) {
        return normalize(upCandidate);
    }

    const Vec3 rightCandidate = cross(camera.right(), tangent);
    if (length(rightCandidate) > 1.0e-4F) {
        return normalize(rightCandidate);
    }

    throw std::invalid_argument("Line direction is degenerate relative to camera basis.");
}

Vec3 computeExpansionDirection(const Vec3& tangent, const Camera& camera) {
    const Vec3 cameraForward = camera.forward();
    const Vec3 perpendicular = cross(cameraForward, tangent);

    if (length(perpendicular) > 1.0e-4F) {
        return normalize(perpendicular);
    }

    return fallbackExpansionAxis(tangent, camera);
}

Vec3 normalizedDirection(const Vec3& start, const Vec3& end) {
    const float segmentLength = lineLength(start, end);
    if (segmentLength == 0.0F) {
        throw std::invalid_argument("Start and end point must be different.");
    }

    return (end - start) / segmentLength;
}

}  // namespace

float lineLength(const Vec3& start, const Vec3& end) {
    return length(end - start);
}

LineMesh buildLineQuad(const Vec3& start, const Vec3& end, float width, const Camera& camera, const Mat4& model) {
    return buildLineQuad(start, end, LineStyle{width, LineCap::Butt}, camera, model);
}

LineMesh buildLineQuad(const Vec3& start, const Vec3& end, const LineStyle& style, const Camera& camera, const Mat4& model) {
    if (style.width <= 0.0F) {
        throw std::invalid_argument("Line width must be positive.");
    }

    const Vec3 worldStart = transformPoint(model, start);
    const Vec3 worldEnd = transformPoint(model, end);

    const Vec3 tangent = normalizedDirection(worldStart, worldEnd);
    const Vec3 stripDirection = computeExpansionDirection(tangent, camera);
    const Vec3 halfOffset = stripDirection * (style.width * 0.5F);
    const Vec3 capOffset = tangent * ((style.cap == LineCap::Square) ? (style.width * 0.5F) : 0.0F);

    const Vec3 expandedStart = worldStart - capOffset;
    const Vec3 expandedEnd = worldEnd + capOffset;

    LineMesh mesh;
    mesh.vertices = {
        {expandedStart + halfOffset, 1.0F},
        {expandedStart - halfOffset, -1.0F},
        {expandedEnd + halfOffset, 1.0F},
        {expandedEnd - halfOffset, -1.0F},
    };
    mesh.indices = {0, 1, 2, 2, 1, 3};

    return mesh;
}

LineMesh buildPolylineMesh(const std::vector<Vec3>& points, const LineStyle& style, const Camera& camera, const Mat4& model) {
    if (points.size() < 2) {
        throw std::invalid_argument("Polyline requires at least 2 points.");
    }

    std::vector<Vec3> worldPoints;
    worldPoints.reserve(points.size());
    for (const Vec3& point : points) {
        worldPoints.push_back(transformPoint(model, point));
    }

    LineMesh mesh;

    for (std::size_t i = 0; i + 1 < worldPoints.size(); ++i) {
        Vec3 segmentStart = worldPoints[i];
        Vec3 segmentEnd = worldPoints[i + 1];

        if (style.cap == LineCap::Square) {
            const Vec3 tangent = normalizedDirection(segmentStart, segmentEnd);
            const float halfWidth = style.width * 0.5F;

            if (i == 0) {
                segmentStart = segmentStart - (tangent * halfWidth);
            }

            if (i + 1 == worldPoints.size() - 1) {
                segmentEnd = segmentEnd + (tangent * halfWidth);
            }
        }

        appendMesh(mesh, buildLineQuad(segmentStart, segmentEnd, LineStyle{style.width, LineCap::Butt}, camera, identityMatrix()));
    }

    return mesh;
}

LineMesh buildBatchedLineMesh(const std::vector<std::vector<Vec3>>& polylines, const LineStyle& style, const Camera& camera, const Mat4& model) {
    LineMesh mesh;

    for (const auto& polyline : polylines) {
        appendMesh(mesh, buildPolylineMesh(polyline, style, camera, model));
    }

    return mesh;
}

}
