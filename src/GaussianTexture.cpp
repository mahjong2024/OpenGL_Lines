#include "opengl_lines/GaussianTexture.h"

#include <cmath>
#include <stdexcept>

namespace ogl_lines { // 生成高斯核心LUT

std::vector<float> buildGaussianAlphaLut(const GaussianTextureSpec& spec) {
    if (spec.sampleCount < 2) {
        throw std::invalid_argument("Gaussian texture requires at least 2 samples.");
    }

    if (spec.sigma <= 0.0F) {
        throw std::invalid_argument("Gaussian sigma must be positive.");
    }

    std::vector<float> alpha(spec.sampleCount, 0.0F);

    for (int i = 0; i < spec.sampleCount; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(spec.sampleCount - 1);
        const float distance = t;
        alpha[static_cast<std::size_t>(i)] = std::exp(-(distance * distance) / (2.0F * spec.sigma * spec.sigma));
    }

    return alpha;
}

}
