#pragma once
#include "EffectTabs.hpp"

// Keep the original a/b keys and file names for existing profiles.
namespace looks {
constexpr char const* keys[]={"primary","secondary","glow"};
constexpr char const* modes[]={"Off","Rainbow","HSV Wheel","Rainbow","Texture","Static Square","Static Circle","Echo","Metal"};
constexpr char const* switches[]={"reverse","pause","hard","fade","pinned","photo-rotate"};

void save(std::string const& prefix){
    auto m=Mod::get();
    for(int c=0;c<3;c++){
        auto suffix="-"+std::to_string(c);
        auto k=prefix+suffix;
        m->setSavedValue(k+"morph",m->getSavedValue<int>("morph"+suffix,-1));
        m->setSavedValue(k+"mode",cfg.mode[c]);
        m->setSavedValue(k+"angle",cfg.angle[c]);
        m->setSavedValue(k+"speed",cfg.speed[c]);
        m->setSavedValue(k+"length",cfg.length[c]);
        m->setSavedValue(k+"fade-angle",cfg.fadeAngle[c]);
        for(auto field:switches)m->setSavedValue(k+field,m->getSavedValue<bool>(field+suffix,false));
        m->setSavedValue(k+"stamp",m->getSavedValue<std::vector<int>>("stamp"+suffix));
    }
    m->setSavedValue(prefix+"exists",true);
}
inline std::string prefixFor(int index){
    return std::string("look-")+char('a'+index)+"-";
}
void selectSlot(int index,int channel){
    if(index<0 || index>=slotCount || index==activeSlot)return;
    auto m=Mod::get();
    bool inactive=!cfg.mode[channel];
    save(prefixFor(activeSlot));
    std::string prefix=prefixFor(index);
    auto loadMode=[&](int c,int mode){
        mode=effectTabs::migrate(mode);
        if(inactive && c==channel && mode){
            m->setSavedValue(std::string("last-")+char('a'+index)+"-"+std::to_string(c),mode);
            mode=0;
        }
        m->setSettingValue<std::string>(keys[c],std::string(modes[mode]));
    };
    // Keep only the current slot in GPU memory. The files remain on disk.
    for(auto& photo:photos)photo=Photo{};
    if(!m->getSavedValue<bool>(prefix+"exists",false)){
        for(int i=0;i<3;i++){
            auto suffix="-"+std::to_string(i);
            for(auto field:switches)m->setSavedValue(field+suffix,false);
            m->setSavedValue("morph"+suffix,-1);
            m->setSavedValue("angle"+suffix,0);
            m->setSavedValue("fade-angle"+suffix,0);
            m->setSavedValue("speed"+suffix,12);
            m->setSavedValue("length"+suffix,100);
            m->setSavedValue("stamp"+suffix,std::vector<int>{});
            loadMode(i,i==channel?1:0);
        }
    }else{
        for(int c=0;c<3;c++){
            auto suffix="-"+std::to_string(c);
            auto k=prefix+suffix;
            for(auto field:switches)m->setSavedValue(field+suffix,m->getSavedValue<bool>(k+field,false));
            for(auto field:{"angle","speed","length","fade-angle"})
                m->setSavedValue(field+suffix,m->getSavedValue<int>(k+field,0));
            m->setSavedValue("stamp"+suffix,m->getSavedValue<std::vector<int>>(k+"stamp"));
            m->setSavedValue("morph"+suffix,m->getSavedValue<int>(k+"morph",-1));
            int mode=std::clamp(m->getSavedValue<int>(k+"mode",0),0,8);
            loadMode(c,mode);
        }
    }
    m->setSavedValue("active-slot",index);
    reload();
}
}
