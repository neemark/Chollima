#pragma once
// Each slot/layer owns a single record: count, twelve RGB values, twelve widths.
struct LayerPalette {
    int count=6, rgb[12]{}, weight[12]{};
    float stops[48]{};
    int resizeByOne(bool add,int selected){
        if(selected<0 || selected>=count)selected=-1;
        if(add){
            if(count>=12)return selected;
            int at=selected<0?count:selected+1;
            int left=rgb[at-1],right=rgb[at%count];
            // Reuse the spare stop unless it blends into a neighbour.
            int color=rgb[count],width=weight[count];
            if(color==left || color==right){
                color=left^0xffffff;
                if(color==right)color=left^0x808080;
                width=100;
            }
            for(int i=count;i>at;--i){
                rgb[i]=rgb[i-1];
                weight[i]=weight[i-1];
            }
            rgb[at]=color;
            weight[at]=width;
            ++count;
            return at;
        }
        if(selected<0)return -1;
        if(count>2){
            int removed=rgb[selected],width=weight[selected];
            for(int i=selected;i<count-1;i++){
                rgb[i]=rgb[i+1];weight[i]=weight[i+1];
            }
            --count;
            rgb[count]=removed;weight[count]=width;
        }
        return std::clamp(selected,0,count-1);
    }
    static std::string key(int index,int channel){
        return "palette-v2-"+std::to_string(index)+"-"+std::to_string(channel);
    }
    void save(int index,int channel)const{
        std::vector<int> data{count};
        data.insert(data.end(),rgb,rgb+12);
        data.insert(data.end(),weight,weight+12);
        Mod::get()->setSavedValue(key(index,channel),data);
    }
    static LayerPalette read(int index,int channel){
        auto m=Mod::get();
        auto data=m->getSavedValue<std::vector<int>>(key(index,channel));
        LayerPalette p;
        bool legacy=data.size()!=25;
        if(!legacy){
            p.count=data[0];
            for(int i=0;i<12;i++){
                p.rgb[i]=data[i+1];
                p.weight[i]=data[i+13];
            }
        }else{
            // The old active slot lived in global keys. Capture its identity
            // once so another slot can never inherit those values on load.
            int original=m->getSavedValue<int>("palette-legacy-source",-1);
            if(original<0){
                original=activeSlot;
                m->setSavedValue("palette-legacy-source",original);
            }
            bool live=index==original;
            auto prefix=live?std::string{}:std::string("look-")+char('a'+index)+"-";
            p.count=m->getSavedValue<int>(prefix+(live?"palette-size":"count"),6);
            for(int i=0;i<12;i++){
                p.rgb[i]=m->getSavedValue<int>(prefix+"stop-"+std::to_string(i),defaults[i]);
                p.weight[i]=m->getSavedValue<int>(prefix+(live?"width-":"weight")+std::to_string(i),100);
            }
        }
        p.count=std::clamp(p.count,2,12);
        for(int i=0;i<12;i++){
            p.weight[i]=std::clamp(p.weight[i],10,300);
            p.stops[i*4+3]=p.weight[i]*.01f;
            for(int k=0;k<3;k++)p.stops[i*4+k]=((p.rgb[i]>>(16-k*8))&255)/255.f;
        }
        if(legacy)p.save(index,channel);
        return p;
    }
};
