#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace gradientStrip {
constexpr int width=2048;
using Pixels=std::array<unsigned char,width*2*4>;

// One sweep across weighted stops, done only on configuration changes.
// Sample cyclic ramps at i/N so linear filtering also joins the last texel
// to the first. Hard bands are sampled at texel centres instead.
inline void row(unsigned char* out,float const* stops,int count,bool cycle,bool hard,int softness=100){
    int span=cycle || hard?count:count-1;
    float total=0;
    for(int i=0;i<span;++i)total+=stops[4*i+3];
    int i=0;
    float begin=0;
    for(int x=0;x<width;++x){
        float pos=(x+(hard?.5f:0.f))*total/(cycle||hard?width:width-1);
        while(i+1<span && pos>begin+stops[4*i+3]){
            begin+=stops[4*i+3];++i;
        }
        auto a=stops+4*i;
        auto b=i+1<count?a+4:stops;
        float t=hard?0.f:std::clamp((pos-begin)/a[3],0.f,1.f);
        if(!hard && softness<100)t=std::max(0.f,1.f+(t-1.f)*100.f/std::max(1,softness));
        for(int k=0;k<3;++k)*out++=static_cast<unsigned char>(std::lround(255.f*(a[k]+(b[k]-a[k])*t)));
        *out++=255;
    }
}
inline void build(Pixels& pixels,float const* base,int count,float const* target,int second,bool cycle,bool hard,int softness=100){
    row(pixels.data(),base,count,cycle,hard,softness);
    auto dest=pixels.data()+width*4;
    if(second>=2)row(dest,target,second,cycle,hard,softness);
    else std::copy_n(pixels.data(),width*4,dest);
}
}
