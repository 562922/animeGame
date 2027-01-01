#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace aincrad_render::terrain_filter {
// These enums are defined by EXT_texture_filter_anisotropic, not by
// baseline GLES2. Never query or set them on an unsupported context.
inline constexpr unsigned textureMaxAnisotropy=0x84FE;
inline constexpr unsigned maxTextureAnisotropy=0x84FF;
inline constexpr bool valid(unsigned requested) noexcept{
    return requested==1||requested==2||requested==4||requested==8||requested==16;
}
inline float select(unsigned requested,bool supported,float maximum) noexcept{
    if(!valid(requested)||requested==1||!supported||!std::isfinite(maximum)||maximum<=1.f)return 1.f;
    return std::min(float(requested),maximum);
}
struct Result{
    unsigned requested{1};
    float available{1},applied{1};
    std::size_t textures{};
    bool supported{},verified{true};
};
} // namespace aincrad_render::terrain_filter
