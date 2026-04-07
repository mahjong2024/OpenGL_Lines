#pragma once

#include <vector>

namespace ogl_lines {

struct GaussianTextureSpec {
    int sampleCount = 256;
    float sigma = 0.35F;
};

std::vector<float> buildGaussianAlphaLut(const GaussianTextureSpec& spec);

}
