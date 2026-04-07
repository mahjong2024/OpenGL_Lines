#include "opengl_lines/Camera.h"
#include "opengl_lines/GaussianTexture.h"
#include "opengl_lines/LineMesh.h"
#include "opengl_lines/Math3D.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool nearlyEqual(float lhs, float rhs, float epsilon = 1.0e-4F) {
    return std::fabs(lhs - rhs) <= epsilon;
}

bool nearlyEqualVec3(const ogl_lines::Vec3& lhs, const ogl_lines::Vec3& rhs, float epsilon = 1.0e-4F) {
    return nearlyEqual(lhs.x, rhs.x, epsilon) &&
        nearlyEqual(lhs.y, rhs.y, epsilon) &&
        nearlyEqual(lhs.z, rhs.z, epsilon);
}

void testGaussianTexture() {
    const auto lut = ogl_lines::buildGaussianAlphaLut({16, 0.3F});

    require(lut.size() == 16, "Gaussian LUT should match requested sample count.");
    require(nearlyEqual(lut.front(), 1.0F), "Gaussian LUT should start at full opacity.");
    require(lut.back() < lut.front(), "Gaussian LUT should fade toward the edge.");

    for (std::size_t i = 1; i < lut.size(); ++i) {
        require(lut[i] <= lut[i - 1], "Gaussian LUT should be monotonically non-increasing.");
    }
}

void testLineQuadForHorizontalSegment() {
    const ogl_lines::Camera camera{};
    const ogl_lines::LineMesh mesh = ogl_lines::buildLineQuad({0.0F, 0.0F, 0.0F}, {10.0F, 0.0F, 0.0F}, 4.0F, camera);

    require(mesh.vertices.size() == 4, "Line quad should have 4 vertices.");
    require(mesh.indices.size() == 6, "Line quad should have 6 indices.");

    const ogl_lines::Vec3 offset = mesh.vertices[0].position - mesh.vertices[1].position;
    require(nearlyEqual(ogl_lines::length(offset), 4.0F), "Opposite strip vertices should be separated by the requested width.");
    require(nearlyEqual(mesh.vertices[0].position.z, mesh.vertices[1].position.z), "Expansion should stay on the camera-facing plane.");
    require(nearlyEqual(mesh.vertices[2].position.x, 10.0F), "End vertices should preserve segment end x.");
    require(mesh.vertices[0].side > 0.0F && mesh.vertices[1].side < 0.0F, "Sides should encode strip direction.");
}

void testLineLength() {
    require(nearlyEqual(ogl_lines::lineLength({0.0F, 0.0F, 0.0F}, {0.0F, 3.0F, 4.0F}), 5.0F), "Line length should follow Euclidean distance.");
}

void testSquareCapExtendsLine() {
    const ogl_lines::Camera camera{};
    const ogl_lines::LineMesh mesh = ogl_lines::buildLineQuad(
        {0.0F, 0.0F, 0.0F},
        {10.0F, 0.0F, 0.0F},
        ogl_lines::LineStyle{4.0F, ogl_lines::LineCap::Square},
        camera
    );

    require(nearlyEqual(mesh.vertices[0].position.x, -2.0F), "Square cap should extend start by half width.");
    require(nearlyEqual(mesh.vertices[2].position.x, 12.0F), "Square cap should extend end by half width.");
}

void testPolylineMeshBuildsMultipleSegments() {
    const ogl_lines::Camera camera{};
    const ogl_lines::LineMesh mesh = ogl_lines::buildPolylineMesh(
        {
            {0.0F, 0.0F, 0.0F},
            {10.0F, 0.0F, 0.0F},
            {10.0F, 10.0F, 0.0F},
        },
        ogl_lines::LineStyle{4.0F, ogl_lines::LineCap::Butt},
        camera
    );

    require(mesh.vertices.size() == 8, "Two polyline segments should contribute two quads.");
    require(mesh.indices.size() == 12, "Two polyline segments should contribute two triangles each.");
}

void testBatchedMeshAppendsPolylines() {
    const ogl_lines::Camera camera{};
    const ogl_lines::LineMesh mesh = ogl_lines::buildBatchedLineMesh(
        {
            {{0.0F, 0.0F, 0.0F}, {10.0F, 0.0F, 0.0F}},
            {{20.0F, 0.0F, 0.0F}, {20.0F, 10.0F, 0.0F}, {30.0F, 10.0F, 0.0F}},
        },
        ogl_lines::LineStyle{6.0F, ogl_lines::LineCap::Butt},
        camera
    );

    require(mesh.vertices.size() == 12, "Batching should append vertices from all polylines.");
    require(mesh.indices.size() == 18, "Batching should append indices with corrected offsets.");
}

void testExpansionDirectionIsOrthogonalToCameraForwardAndSegment() {
    const ogl_lines::Camera camera{{0.0F, 0.0F, 8.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}};
    const ogl_lines::LineMesh mesh = ogl_lines::buildLineQuad(
        {-1.0F, 0.0F, 0.0F},
        {1.0F, 0.0F, 0.0F},
        ogl_lines::LineStyle{0.5F, ogl_lines::LineCap::Butt},
        camera
    );

    const ogl_lines::Vec3 offset = mesh.vertices[0].position - mesh.vertices[1].position;
    const ogl_lines::Vec3 tangent = ogl_lines::normalize(ogl_lines::Vec3{2.0F, 0.0F, 0.0F});

    require(nearlyEqual(ogl_lines::dot(offset, camera.forward()), 0.0F), "Strip width direction must stay orthogonal to camera forward.");
    require(nearlyEqual(ogl_lines::dot(offset, tangent), 0.0F), "Strip width direction must stay orthogonal to line tangent.");
}

void testModelRotationKeepsExpandedWidthStable() {
    const ogl_lines::Camera camera{{0.0F, 0.0F, 8.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}};
    const ogl_lines::Mat4 model = ogl_lines::multiply(
        ogl_lines::rotationYMatrix(0.7F),
        ogl_lines::rotationXMatrix(0.4F)
    );

    const ogl_lines::LineMesh mesh = ogl_lines::buildLineQuad(
        {-1.0F, 0.0F, 0.0F},
        {1.0F, 0.0F, 0.0F},
        ogl_lines::LineStyle{0.6F, ogl_lines::LineCap::Butt},
        camera,
        model
    );

    const ogl_lines::Vec3 offset = mesh.vertices[0].position - mesh.vertices[1].position;
    require(nearlyEqual(ogl_lines::length(offset), 0.6F), "Rotation should not change the expanded strip width.");
    require(nearlyEqual(ogl_lines::dot(offset, camera.forward()), 0.0F, 1.0e-3F), "Rotation should keep strip width orthogonal to camera forward.");
}

}  // namespace

int main() {
    try {
        testGaussianTexture();
        testLineQuadForHorizontalSegment();
        testLineLength();
        testSquareCapExtendsLine();
        testPolylineMeshBuildsMultipleSegments();
        testBatchedMeshAppendsPolylines();
        testExpansionDirectionIsOrthogonalToCameraForwardAndSegment();
        testModelRotationKeepsExpandedWidthStable();
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }

    std::cout << "All tests passed.\n";
    return 0;
}
