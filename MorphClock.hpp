#pragma once
#include <cmath>
struct MorphClock {
    int slot=-1,target=-1;
    float phase=0,amount=0;
    void update(int nextSlot,int nextTarget,float step){
        if(nextTarget<0 || slot!=nextSlot || target!=nextTarget){
            slot=nextSlot;target=nextTarget;
            phase=amount=0;
            return;
        }
        if(!step)return;
        phase=std::fmod(phase+step,1.f);
        amount=.5f-.5f*std::cos(phase*6.2831853f);
    }
};
