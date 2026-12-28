#pragma once
#include "Presets.hpp"

// UI order differs from serialized IDs. Only include other populated slots.
struct RgbChoices {
    int ids[15]{},count=0;
    template<class Exists>
    RgbChoices(int active,Exists exists){
        for(int p=0;p<9;p++)ids[count++]=6+palettes::targetId(p);
        for(int i=0;i<6;i++)if(i!=active && exists(i))ids[count++]=i;
    }
    int find(int id)const{
        for(int i=0;i<count;i++)if(ids[i]==id)return i;
        return -1;
    }
    int step(int id,int delta)const{
        int pos=find(id);
        return ids[pos<0?0:(pos+delta+count)%count];
    }
    int initial(int saved,int size,int const* rgb)const{
        if(find(saved)>=0)return saved;
        auto rainbow=palettes::get(0);
        if(size!=rainbow.count)return ids[0];
        for(int i=0;i<size;i++)if(rgb[i]!=rainbow.colors[i])return ids[0];
        return ids[1];
    }
};
