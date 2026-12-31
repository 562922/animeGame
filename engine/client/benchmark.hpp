#pragma once
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <optional>
#include <utility>
#include <string_view>
#include <vector>
#include <cardinal/vertical_slice.hpp>

namespace aincrad_render {
constexpr double frameBudget120=1000.0/120.0;
constexpr unsigned benchmarkRouteLength=240;
struct BenchSettings {
    unsigned frames{},warmup{60},cap{120},width{960},height{600};
    bool vsync{true},touch{},gpuTimer{true},gpuPasses{},highQuality{},fixedLod{};
    int gpuPass{-1}; // -1: all labelled stages, otherwise selected stage
};
inline std::optional<unsigned> boundedUnsigned(std::string_view s,unsigned min,unsigned max){
    if(s.empty())return std::nullopt;
    unsigned value{};
    const auto parsed=std::from_chars(s.data(),s.data()+s.size(),value);
    if(parsed.ec!=std::errc{}||parsed.ptr!=s.data()+s.size()||value<min||value>max)return std::nullopt;
    return value;
}
inline std::optional<std::pair<unsigned,unsigned>> benchmarkSize(std::string_view s){
    const auto x=s.find('x');if(x==std::string_view::npos)return std::nullopt;
    auto w=boundedUnsigned(s.substr(0,x),640,3840),h=boundedUnsigned(s.substr(x+1),420,2160);
    if(!w||!h)return std::nullopt;
    return std::pair<unsigned,unsigned>{*w,*h};
}
// The same fixed 60 Hz simulation input sequence on every machine, one
// tick per rendered frame. This compares scene workloads, not simulation
// time under real-time lag. Reset synthetic session at each route boundary.
inline cardinal::ControlFrame benchmarkControl(unsigned sample){
    const unsigned i=sample%benchmarkRouteLength;
    cardinal::ControlFrame c;
    if(i<60)c.forward=1;
    else if(i<100)c.attack=true;
    else if(i<160)c.orbit=1;
    else if(i<200)c.forward=1;
    else if(i<220)c.attack=true;
    else c.orbit=-1;
    return c;
}
struct FrameStats{
    std::size_t count{},overBudget{};
    double p50{},p95{},p99{},mean{},total{};
    double overPercent()const{return count?100.0*double(overBudget)/double(count):0.0;}
};
inline std::optional<FrameStats> summarizeFrames(std::vector<double> samples){
    if(samples.empty())return std::nullopt;
    for(double v:samples)if(!std::isfinite(v)||v<0)return std::nullopt;
    std::sort(samples.begin(),samples.end());
    const auto quantile=[&](unsigned p){return samples[(samples.size()*p+99)/100-1];};
    FrameStats r;
    r.count=samples.size();r.overBudget=std::count_if(samples.begin(),samples.end(),[](double v){return v>frameBudget120;});
    r.p50=quantile(50);r.p95=quantile(95);r.p99=quantile(99);
    r.total=std::accumulate(samples.begin(),samples.end(),0.0);r.mean=r.total/double(r.count);
    return r;
}
} // namespace aincrad_render
