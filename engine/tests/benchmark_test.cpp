#include "../client/benchmark.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace aincrad_render;
int main(){
    assert(!boundedUnsigned("",0,10)&&!boundedUnsigned("-1",0,10)&&!boundedUnsigned("1x",0,10));
    assert(!boundedUnsigned("9999999999999999999",0,10)&&!boundedUnsigned("11",0,10));
    assert(boundedUnsigned("0",0,10)==0&&boundedUnsigned("10",0,10)==10);
    const auto size=benchmarkSize("1920x1080");assert(size&&size->first==1920&&size->second==1080);
    assert(!benchmarkSize("0x1080")&&!benchmarkSize("1920x-1")&&!benchmarkSize("1920x1080x")&&!benchmarkSize("4000x2160"));
    assert(!summarizeFrames({})&&!summarizeFrames({1,-1})&&!summarizeFrames({std::numeric_limits<double>::infinity()}));
    auto one=summarizeFrames({8.0});assert(one&&one->p50==8.0&&one->p95==8.0&&one->p99==8.0&&one->overBudget==0);
    std::vector<double> v;for(int i=100;i>0;--i)v.push_back(i);
    auto s=summarizeFrames(v);assert(s&&s->count==100&&s->p50==50&&s->p95==95&&s->p99==99&&s->overBudget==92&&s->mean==50.5&&s->total==5050);
    auto edge=summarizeFrames({frameBudget120,frameBudget120+.001});assert(edge&&edge->overBudget==1&&edge->overPercent()==50);
    assert(benchmarkControl(0).forward==1&&benchmarkControl(60).attack&&benchmarkControl(100).orbit==1);
    assert(benchmarkControl(160).forward==1&&benchmarkControl(200).attack&&benchmarkControl(220).orbit==-1);
    auto launch=[](){cardinal::VerticalSlice g(false);for(unsigned i=0;i<benchmarkRouteLength;i++)g.tick(benchmarkControl(i),1.f/60);return g;};
    auto a=launch(),b=launch();assert(a.position().x==b.position().x&&a.position().z==b.position().z&&a.yaw()==b.yaw()&&a.defeats()==b.defeats());
    assert(a.position().z!=0||a.position().x!=0);assert(benchmarkControl(240).forward==benchmarkControl(0).forward);
    std::cout<<"Benchmark bounds, percentile and deterministic route tests passed\n";
}
