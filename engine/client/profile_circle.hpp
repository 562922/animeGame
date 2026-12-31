#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace aincrad_render {
// Exactly the authored profile's float angles, including the duplicated
// geometry seam at j==sectors (U remains 1 there). No approximation,
// quantization or per-actor allocation.
struct ProfileCircleSample {
    float cosine{},sine{},front5{},ridgeShape{},u{},coatFactor{};
};
using ProfileCircle=std::array<ProfileCircleSample,13>;
inline ProfileCircle makeProfileCircle(unsigned sectors){
    if(sectors!=6&&sectors!=10&&sectors!=12)throw std::invalid_argument("Unsupported actor profile sectors");
    ProfileCircle result{};
    constexpr float pi=3.14159265359f;
    for(unsigned j=0;j<=sectors;j++){
        const float a=2*pi*float(j%sectors)/sectors,co=std::cos(a),si=std::sin(a);
        const float front=std::max(0.f,si),front2=front*front,front5=front2*front2*front;
        const float top=std::max(0.f,-si),bottom=std::max(0.f,si);
        result[j]={co,si,front5,front5*front,float(j)/sectors,1.f-.30f*top*top-.12f*bottom*bottom};
    }
    return result;
}
inline const ProfileCircle& profileCircle(unsigned sectors){
    static const auto low=makeProfileCircle(6),high=makeProfileCircle(10),ridge=makeProfileCircle(12);
    switch(sectors){case 6:return low;case 10:return high;case 12:return ridge;default:throw std::invalid_argument("Unsupported actor profile sectors");}
}
} // namespace aincrad_render
