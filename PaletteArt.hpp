#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Keep the round pause icon and match the square swatches in the Garage.
namespace badge {
struct Ink {unsigned char r,g,b,a=255;};
inline Ink sample(float x,float y,float w,float h,bool active){
    constexpr Ink white{255,255,255},black{4,8,15},hole{0,0,0,0};
    if(!active){
        float radius=std::hypot(x,y);
        if(radius>12.9f)return hole;
        if(radius>11.9f)return white;
        if(radius>10.9f)return black;
        constexpr Ink navy{13,28,50};
        if(radius>9.6f || std::hypot(x-7.3f,y-5.8f)<5.4f ||
           (x>4.5f && y>3.5f) || std::hypot(x+.1f,y-3.1f)<2.05f)return navy;
        constexpr Ink paint[]={{255,61,94},{255,153,27},{255,231,41},{73,245,109},
                               {50,232,255},{67,129,255},{170,99,255},{255,63,211}};
        for(int i=0;i<8;i++){
            float theta=-.16f-.585f*i;
            float dx=x-6.64f*std::cos(theta),dy=y-6.64f*std::sin(theta);
            if(dx*dx+dy*dy<3.06f)return paint[i];
        }
        return white;
    }
    float dx=std::max(0.f,std::abs(x)-w/2+3.4f);
    float dy=std::max(0.f,std::abs(y)-h/2+3.4f);
    float d=std::hypot(dx,dy);
    if(d>3.4f)return hole;
    if(d>2.42f)return {0,0,0};
    return white; // The layer shader supplies the live palette inside the rim.
}
inline std::vector<Ink> render(int w,int h,bool active){
    std::vector<Ink> pixels(w*h*16);
    for(int y=0;y<h*4;y++)for(int x=0;x<w*4;x++)
        pixels[y*w*4+x]=sample((x+.5f)/4-w*.5f,(y+.5f)/4-h*.5f,float(w),float(h),active);
    return pixels;
}
}

