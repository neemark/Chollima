#pragma once
constexpr int defaults[]={0xff0000,0xffff00,0x00ff00,0x00ffff,0x0000ff,0xff00ff,0xff8040,0x8040ff,0x40ff88,0x409fff,0xff4070,0xffffff};
constexpr int presetColors[][3]={
    {0xff308f,0xcd53ff,0x6723e8},{0x113cff,0x00d4ff,0x46ffe3},
    {0xff3030,0xff7900,0xffe153},{0x006a67,0x11df8f,0xc3ff5a},
    {0x351575,0x716bff,0xff84ca},{0xff4664,0xff9691,0xffefb4}
};
namespace styles {
struct Style {const char* name; int mode,angle,speed,length,shine; bool reverse;};
constexpr Style all[]={
    {"Chrome",8,45,35,100,2,true},{"Satin",8,20,12,165,1,false},{"Foil",8,135,48,65,3,false},
    {"Drift",1,15,12,160,2,false},{"Rush",1,90,70,55,2,true},{"Prism",2,45,24,100,2,false},
    {"Still",5,45,0,120,2,false},{"Ripple",7,45,35,100,2,true},{"Orbit",2,90,48,100,2,true}
};
}
namespace palettes {
struct Preset {char const* name; int count; const int* colors;};
constexpr int mono[]={0x111111,0xffffff};
constexpr int neon[]={0xff0080,0x5100ff,0x00ffea,0xaaff00};
constexpr Preset all[]={
    {"Rainbow",6,defaults},
    {"Orchid",3,presetColors[0]},{"Ocean",3,presetColors[1]},
    {"Fire",3,presetColors[2]},{"Lime",3,presetColors[3]},
    {"Dusk",3,presetColors[4]},{"Peach",3,presetColors[5]},
    {"Mono",2,mono},{"Neon",4,neon}
};
constexpr Preset get(int index){return all[index];}
// Preserve stored Morph IDs for the original six presets.
constexpr int targetId(int preset){return preset==0?6:preset<=6?preset-1:preset;}
constexpr int presetId(int target){return target==6?0:target<6?target+1:target;}
}
