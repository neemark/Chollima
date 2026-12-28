#pragma once
namespace userStyles {
using Data=std::vector<int>;
using Names=std::vector<std::string>;
constexpr auto listKey="user-style-names-v1";
constexpr auto paletteList="user-palette-names-v1";
inline std::string key(std::string const& name,bool colors=false){return (colors?"user-palette-v1-":"user-style-v1-")+name;}
inline Names names(bool colors=false){return Mod::get()->getSavedValue<Names>(colors?paletteList:listKey);}
inline Data read(std::string const& name,bool colors=false){return Mod::get()->getSavedValue<Data>(key(name,colors));}
inline bool valid(Data const& d){
    return (d.size()==56 || ((d.size()==71 || (d.size()==96 && d[71]>=2 && d[71]<=12)) && d[56]>=2 && d[56]<=12)) && effectTabs::gradient(d[0]) && d[1]>=0 && d[1]<=360 &&
           d[2]>=0 && d[2]<=120 && d[3]>=20 && d[3]<=300 && d[4]>=1 && d[4]<=3;
}
// Keep the original 56 fields readable for pre-1.16 presets.
inline Data capture(int c){
    auto m=Mod::get();
    auto suffix="-"+std::to_string(c);
    Data d{cfg.mode[c]?cfg.mode[c]:cfg.lastMode[c],cfg.angle[c],cfg.speed[c],cfg.length[c],
        cfg.shine[c],cfg.back[c],cfg.paused[c],cfg.hard[c],cfg.fade[c],cfg.fadeAngle[c],
        cfg.target[c].index,cfg.pinned[c]};
    for(auto width:cfg.palette[c].weight)d.push_back(width);
    auto stamp=m->getSavedValue<Data>("stamp"+suffix);
    stamp.resize(32);
    d.insert(d.end(),stamp.begin(),stamp.end());
    d.push_back(cfg.palette[c].count);
    for(auto rgb:cfg.palette[c].rgb)d.push_back(rgb);
    d.push_back(cfg.softness[c]);d.push_back(cfg.bands[c]);
    auto& target=cfg.target[c];
    if((target.index>=0 && target.index<slotCount) || target.index==savedRamp::id)
        savedRamp::append(d,target);
    return d;
}
inline void restore(Data const& d,int c,bool colors=false){
    if(!valid(d))return;
    auto m=Mod::get();
    auto suffix="-"+std::to_string(c);
    auto p=cfg.palette[c];
    if(d.size()>=71){
        p.count=d[56];
        for(int i=0;i<12;++i)p.rgb[i]=d[57+i]&0xffffff;
    }
    for(int i=0;i<p.count;i++)p.weight[i]=std::clamp(d[12+i],10,300);
    p.save(activeSlot,c);
    if(colors)return;
    auto k=shineKey(activeSlot,c);
    m->setSavedValue("blend-"+k,d.size()>=71?d[69]:100);
    m->setSavedValue("bands-"+k,d.size()>=71?d[70]:100);
    m->setSavedValue("angle"+suffix,d[1]);
    m->setSavedValue("speed"+suffix,d[2]);
    m->setSavedValue("length"+suffix,d[3]);
    m->setSavedValue(shineKey(activeSlot,c),d[4]);
    m->setSavedValue("reverse"+suffix,bool(d[5]));
    m->setSavedValue("pause"+suffix,bool(d[6]));
    m->setSavedValue("hard"+suffix,bool(d[7]));
    m->setSavedValue("fade"+suffix,bool(d[8]));
    m->setSavedValue("fade-angle"+suffix,std::clamp(d[9],0,360));
    int target=d[10]>=0 && d[10]<savedRamp::id && d[10]!=activeSlot?d[10]:-1;
    if(d.size()==96){
        m->setSavedValue(savedRamp::key(activeSlot,c),Data(d.begin()+71,d.end()));
        target=savedRamp::id;
    }
    m->setSavedValue("morph"+suffix,target);
    m->setSavedValue("pinned"+suffix,bool(d[11]));
    m->setSavedValue("stamp"+suffix,Data(d.begin()+24,d.begin()+56));

}
}
