#pragma once
#include <cstdint>
#include <span>
#include <cstring>

namespace photoHeader {
struct Size {
    uint32_t width=0,height=0;
    bool valid()const{return width && height && width<=8192 && height<=8192;}
};
// Reject oversized images before CCImage allocates a decoded raster.
// Full image validation stays in the PNG/JPEG decoder.
inline Size read(std::span<uint8_t const> bytes){
    auto n=bytes.size();
    auto word=[&](size_t i)->uint32_t{return (uint32_t(bytes[i])<<8)|bytes[i+1];};
    static constexpr uint8_t png[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82};
    if(n>=33 && !std::memcmp(bytes.data(),png,sizeof(png)))
        return {(word(16)<<16)|word(18),(word(20)<<16)|word(22)};
    if(n<4 || word(0)!=0xffd8)return {};
    size_t i=2;
    while(i<n && bytes[i]==0xff){
        while(i<n && bytes[i]==0xff)++i;
        if(n-i<3)return {};
        unsigned tag=bytes[i++];
        if(tag==0xda || tag==0xd9)return {};
        auto length=word(i);
        if(length<2 || length>n-i)return {};
        if(tag>=0xc0 && tag<=0xcf && tag!=0xc4 && tag!=0xc8 && tag!=0xcc){
            if(length<11 || length!=8+3*bytes[i+7])return {};
            return {word(i+5),word(i+3)};
        }
        i+=length;
    }
    return {};
}
}
