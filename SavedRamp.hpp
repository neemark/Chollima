#pragma once
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
// The first 15 IDs select live slots or built-in palettes. An embedded
// target belongs to one slot and layer, independent of the source slot.
namespace savedRamp {
constexpr int id=15;
using Data=std::vector<int>;
inline std::string key(int slot,int channel){
    return "embedded-rgb-"+std::to_string(slot)+"-"+std::to_string(channel);
}
template<class Target>
void append(Data& data,Target const& target){
    if(target.count<2 || target.count>12)return;
    data.push_back(target.count);
    for(int i=0;i<12;i++){
        if(i>=target.count){data.push_back(0);data.push_back(100);continue;}
        auto a=target.stops+4*i;
        int rgb=0;
        for(int j=0;j<3;j++)rgb=rgb*256+int(std::lround(255.f*a[j]));
        data.push_back(rgb);
        data.push_back(int(std::lround(100.f*a[3])));
    }
}
template<class Target>
bool load(Data const& data,Target& target){
    if(data.size()!=25 || data[0]<2 || data[0]>12)return false;
    target.count=data[0];target.index=id;
    for(int i=0;i<target.count;i++){
        int rgb=data[1+2*i];
        for(int j=0;j<3;j++)target.stops[4*i+j]=((rgb>>(16-j*8))&255)/255.f;
        target.stops[4*i+3]=.01f*std::clamp(data[2+2*i],10,300);
    }
    return true;
}
}
