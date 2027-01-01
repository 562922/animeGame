#pragma once
#include "flora.hpp"
#include <array>
#include <cmath>

namespace aincrad_render::armor_palette {
// Original authored pigment at existing mesh samples. These are broad
// polished/tool-contact areas and recessed material tones, not another
// procedural texture pass, baked lighting map or copied costume.
using flora::Rgb;
inline float smooth(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
inline Rgb color(Rgb original,float gain,std::array<float,3> tint){
    Rgb result{};
    for(unsigned k=0;k<3;++k)
        result[k]=std::uint8_t(std::clamp(std::lround(float(original[k])*gain+tint[k]),0l,255l));
    return result;
}
inline Rgb cuirass(Rgb original,unsigned row,unsigned sector){
    const float a=2.f*flora::pi*float(sector%16u)/16.f;
    const float front=std::max(0.f,std::sin(a)),back=std::max(0.f,-std::sin(a));
    const float side=std::cos(a)*std::cos(a),ridge=front*front*front*front;
    const bool lip=row==1||row==4||row==7,groove=row==0||row==3||row==6;
    const float panel=1.f-.15f*side+.09f*ridge+.04f*back*back;
    const float gain=panel*(groove?.88f:lip?1.055f:1.f);
    const float oxidation=side*(groove?1.f:.55f);
    // Warm lower seam oxidation, cool burnished ridge, and restrained
    // brighter rolled rims. Existing brass rivets are untouched.
    return color(original,gain,{5.f*oxidation+2.f*float(lip),
        2.f*oxidation+2.f*ridge,-6.f*oxidation+5.f*ridge});
}
inline Rgb boot(Rgb original,unsigned row,float x,float z){
    if(row<2)return original;
    const float toe=smooth(z/.19f),heel=smooth(-z/.085f);
    const float tongue=(1.f-smooth(std::abs(x)/.076f))*smooth((z+.075f)/.12f);
    const float wear=row==2?.12f*toe+.08f*heel:.065f*(1.f-tongue);
    const float gain=1.f-wear+.12f*tongue;
    return color(original,gain,{7.f*tongue+3.f*toe,3.f*tongue,-4.f*heel});
}
inline Rgb greave(Rgb original,unsigned row,unsigned column,bool plate){
    if(plate){
        // The raised side lips and upper/lower rim receive a narrow
        // burnished tint; recessed facets and shin center stay distinct.
        const bool lip=column==1||column==5||row==0||row==3;
        const float ridge=column==3?1.f:0.f;
        return color(original,lip?1.04f:.89f+.15f*ridge,{3.f*float(lip),1.f*ridge,4.f*ridge-3.f*float(lip)});
    }
    // Darker binding at the hem and a slightly warmer rear leather.
    const float a=2.f*flora::pi*float(column%12u)/12.f;
    const float back=std::max(0.f,-std::sin(a));
    return color(original,(row==0||row==3)?.88f:.93f+.09f*back,{4.f*back,1.f*back,-2.f*back});
}
} // namespace aincrad_render::armor_palette
