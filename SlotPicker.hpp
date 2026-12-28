#pragma once
#include "UserStyles.hpp"
#include "MyPresets.hpp"
class SlotPicker final : public Popup {
    int channel=0;
    bool stylesOnly=false;

    std::function<void(int)> applyPreset;
    std::function<void()> changed;
    void choose(CCObject* sender){
        int index=static_cast<CCNode*>(sender)->getTag();
        if(!stylesOnly && index==20){
            auto& palette=cfg.palette[channel];
            std::string hex;
            for(int i=0;i<palette.count;++i){
                if(i)hex+=' ';
                hex+='#';
                for(int bit=20;bit>=0;bit-=4)hex+="0123456789ABCDEF"[(palette.rgb[i]>>bit)&15];
            }
            Notification::create(geode::utils::clipboard::write(hex)?"Copied HEX colors":"Copy failed",NotificationIcon::None)->show();
            return;
        }
        if(index==19){
            MyPresets::open(channel,[self=Ref<SlotPicker>(this)](int i){
                self->applyPreset(i<0?20:self->stylesOnly?100+i:-1-i);
                self->onClose(nullptr);
            },!stylesOnly);
            return;
        }
        if(applyPreset)applyPreset(index);
        else if(index!=activeSlot){
            looks::selectSlot(index,channel);
            changed();
        }
        onClose(nullptr);
    }
    void text(CCNode* parent,std::string title,float x,float y,float scale,const char* font="bigFont.fnt"){
        auto l=CCLabelBMFont::create(title.c_str(),font);
        l->setScale(scale);
        l->setPosition({x,y});
        parent->addChild(l,2);
    }
    bool setupPresets(){
        if(!Popup::init(360,stylesOnly?208:196,"GJ_square02.png"))return false;
        setTitle(stylesOnly?"Settings Presets":"Palettes","goldFont.fnt",.55f,18);
        auto tile=[&](int index,std::string name,float x,float y,int count,auto color){
            auto n=CCSprite::create();n->setContentSize({104,36});
            bool selected=count && cfg.palette[channel].count==count;
            for(int j=0;j<count && selected;j++)selected=cfg.palette[channel].rgb[j]==color(j);
            auto bg=CCScale9Sprite::create(selected?"GJ_button_01.png":"GJ_button_04.png");
            bg->setContentSize({104,36});bg->setPosition({52,18});n->addChild(bg);
            text(n,name,52,count?25:18,.30f);
            float step=count?std::min(14.f,90.f/count):0;
            for(int j=0;j<count;j++){
                auto dot=CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
                if(!dot || !dot->getContentWidth())continue;
                int rgb=color(j);
                dot->setColor({(GLubyte)(rgb>>16),(GLubyte)(rgb>>8),(GLubyte)rgb});
                dot->setPosition({52+(j-(count-1)*.5f)*step,11});
                dot->setScale(std::min(10.f,step-1)/dot->getContentWidth());
                n->addChild(dot,2);
            }
            auto item=CCMenuItemSpriteExtra::create(n,this,menu_selector(SlotPicker::choose));
            item->setTag(index);item->setPosition({x,y});
            m_buttonMenu->addChild(item);
        };
        for(int i=0;i<9;i++){
            if(stylesOnly){
                auto& s=styles::all[i];
                tile(10+i,s.name,70.f+110*(i%3),157.f-41*(i/3),0,[](int){return 0;});
                continue;
            }
            auto p=palettes::get(i);
            tile(i,p.name,70.f+110*(i%3),145.f-41*(i/3),p.count,[&](int j){return p.colors[j];});
        }
        if(stylesOnly)tile(19,"My Presets",180,33,0,[](int){return 0;});
        else {
            tile(9,"Edit Colors",70,22,0,[](int){return 0;});
            tile(20,"Copy",290,22,0,[](int){return 0;});
            tile(19,"My Palettes",180,22,0,[](int){return 0;});
        }
        return true;
    }
    bool setup(){
        if(applyPreset)return setupPresets();
        if(!Popup::init(316,218,"GJ_square02.png"))return false;
        setTitle("Saved Slots","goldFont.fnt",.61f,19);
        auto m=Mod::get();
        for(int i=0;i<slotCount;i++){
            bool active=i==activeSlot;
            auto prefix=active?std::string{}:looks::prefixFor(i);
            bool filled=active || m->getSavedValue<bool>(prefix+"exists",false);
            auto tile=CCSprite::create();
            tile->setContentSize({136,45});
            auto bg=CCScale9Sprite::create(active?"GJ_button_01.png":"GJ_button_04.png");
            bg->setContentSize({136,45});
            bg->setPosition({68,22.5f});
            tile->addChild(bg);
            std::string title="Slot "+std::to_string(i+1);
            if(filled){
                text(tile,title,68,31,.36f,active?"goldFont.fnt":"bigFont.fnt");
                auto source=active?cfg.palette[channel]:LayerPalette::read(i,channel);
                int count=source.count;
                float step=std::min(16.f,114.f/count);
                for(int j=0;j<count;j++){
                    int color=source.rgb[j];
                    auto dot=CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
                    if(!dot || !dot->getContentWidth())continue;
                    dot->setColor({(GLubyte)(color>>16),(GLubyte)(color>>8),(GLubyte)color});
                    dot->setScale(std::min(12.f,step-1)/dot->getContentWidth());
                    dot->setPosition({68+(j-(count-1)*.5f)*step,14});
                    tile->addChild(dot,2);
                }
            }else text(tile,"+  "+title,68,22.5f,.34f);
            auto item=CCMenuItemSpriteExtra::create(tile,this,menu_selector(SlotPicker::choose));
            item->setTag(i);
            item->setPosition({86.f+144.f*(i%2),156.f-51.f*(i/2)});
            m_buttonMenu->addChild(item);
        }
        text(m_mainLayer,"Changes save automatically",158,17,.25f);
        return true;
    }
public:
    static void presets(int c,bool settings,std::function<void(int)> apply){
        auto p=new SlotPicker;
        p->channel=c;
        p->stylesOnly=settings;
        p->applyPreset=std::move(apply);
        if(!p->setup()){delete p;return;}
        p->autorelease();
        p->show();
    }
    static void open(int c,std::function<void()> onChange){
        auto p=new SlotPicker;
        p->channel=c;
        p->changed=std::move(onChange);
        if(!p->setup()){delete p;return;}
        p->autorelease();
        p->show();
    }
};
