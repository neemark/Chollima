#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace harmony {
using Ramp=std::array<int,3>;
using Choices=std::array<Ramp,6>;
struct Snapshot {
    int count=0,selected=0;
    std::array<int,12> colors{},widths{};
    template<class Read> void capture(int size,int index,Read read){
        if(count)return;
        count=size;selected=index;
        for(int i=0;i<12;i++)read(i,colors[i],widths[i]);
    }
    template<class Write> void restore(int& index,Write write){
        if(!count)return;
        for(int i=0;i<12;i++)write(i,colors[i],widths[i]);
        index=selected;count=0;
    }
};
inline int hsv(float hue,float s,float v){
    auto component=[&](float offset){
        float k=std::fmod(hue/60.f+offset+12.f,6.f);
        float f=std::clamp(std::abs(k-3.f)-1.f,0.f,1.f);
        return int(std::round(255.f*v*(1.f-s+s*f)));
    };
    return (component(0)<<16)|(component(4)<<8)|component(2);
}
inline Choices match(int seed){
    float r=(seed>>16)/255.f,g=((seed>>8)&255)/255.f,b=(seed&255)/255.f;
    float v=std::max({r,g,b}),d=v-std::min({r,g,b}),s=v?d/v:0.f;
    float h=d<.025f?315.f:60.f*(v==r?(g-b)/d:v==g?2.f+(b-r)/d:4.f+(r-g)/d);
    if(h<0)h+=360;
    // Prefer violet for a pink anchor and pink for violet. Low-chroma
    // anchors keep their exact RGB while the accents carry the hue.
    float sign=(h>=290 || h<30)?-1.f:1.f;
    float vivid=std::clamp(.52f+.43f*s,.62f,.95f);
    float bright=std::clamp(.55f+.48f*v,.72f,1.f);
    auto tint=[&](float deg,float sat,float val){return hsv(h+sign*deg,sat,val);};
    float shift=h>=290 && h<355?h-268.f:62.f;
    return {{
        {seed,tint(shift*.5f,vivid,bright),tint(shift,.86f,.96f)},
        {seed,tint(-24,vivid,bright),tint(-54,.68f,1)},
        {seed,tint(8,.33f,1),tint(40,.13f,1)},
        {seed,tint(18,.81f,.64f),tint(38,.87f,.28f)},
        {seed,tint(57,.77f,1),tint(112,.91f,1)},
        {seed,tint(-72,.58f,.98f),tint(-163,.79f,.97f)}
    }};
}
inline int sample(Ramp const& ramp,float t){
    t=std::clamp(t,0.f,1.f)*2;
    int i=t>=1;float u=t-i;
    int rgb=0;
    for(int shift:{16,8,0}){
        int a=(ramp[i]>>shift)&255,b=(ramp[i+1]>>shift)&255;
        rgb|=int(std::round(a+(b-a)*u))<<shift;
    }
    return rgb;
}
struct Pixel{unsigned char r,g,b,a;};
constexpr int w=76,h=21,scale=3;
inline std::vector<Pixel> preview(Ramp const& ramp,bool selected){
    std::vector<Pixel> pixels(w*h*scale*scale);
    for(int x=0;x<w*scale;x++){
        int rgb=sample(ramp,(float(x)/scale-2)/(w-4));
        for(int y=0;y<h*scale;y++){
            float dx=std::max(0.f,std::abs((x+.5f)/scale-w*.5f)-w*.5f+4);
            float dy=std::max(0.f,std::abs((y+.5f)/scale-h*.5f)-h*.5f+4);
            float d=dx*dx+dy*dy;
            if(d>16)continue;
            int c=selected && d>7.f?0xffffff:d>(selected?3.f:7.f)?0x081326:rgb;
            pixels[y*w*scale+x]={(unsigned char)(c>>16),(unsigned char)(c>>8),(unsigned char)c,255};
        }
    }
    return pixels;
}
}
