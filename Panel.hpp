#include "Looks.hpp"
#include "RgbChoices.hpp"
#include "SlotPicker.hpp"
class BlendPanel final : public Popup {
    int c=0;
    Slider *blend=nullptr,*bands=nullptr;
    CCLabelBMFont *amount=nullptr,*density=nullptr;
    std::function<void()> changed;
    void updateValues(CCObject*){
        int value=int(std::lround(100*blend->getValue()));
        int stripes=bands?25+int(std::lround(275*bands->getValue())):cfg.bands[c];
        auto m=Mod::get();
        auto k=shineKey(activeSlot,c);
        m->setSavedValue("hard-"+std::to_string(c),!value);
        m->setSavedValue("blend-"+k,value?value:100);
        m->setSavedValue("bands-"+k,stripes);
        amount->setString((value?"Softness "+std::to_string(value)+"%":std::string("Hard")).c_str());
        if(density)density->setString(("Stripes "+std::to_string(stripes)+"%").c_str());
        reload();changed();
    }
    bool setup(bool metal){
        float h=metal?172:114;
        if(!Popup::init(264,h,"GJ_square02.png"))return false;
        setTitle(metal?"Metal":"Blend","goldFont.fnt",.54f,18);
        auto row=[&](CCLabelBMFont*& text,float y,float value){
            text=CCLabelBMFont::create("","bigFont.fnt");
            text->setPosition({132,y});text->setScale(.36f);m_mainLayer->addChild(text);
            auto slider=Slider::create(this,menu_selector(BlendPanel::updateValues),.94f);
            slider->setPosition({132,y-26});m_mainLayer->addChild(slider,4);
            slider->setValue(value);slider->updateBar();return slider;
        };
        blend=row(amount,h-55,cfg.softness[c]*.01f);
        if(metal)bands=row(density,h-113,(cfg.bands[c]-25)/275.f);
        updateValues(nullptr);return true;
    }
public:
    static void open(int channel,bool metal,std::function<void()> callback){
        auto panel=new BlendPanel;
        panel->c=channel;panel->changed=std::move(callback);
        if(!panel->setup(metal)){delete panel;return;}
        panel->autorelease();panel->show();
    }
};
#include "Harmony.hpp"
#include "EffectTabs.hpp"
// A photo starts paused so it stays centered. Do not carry that automatic
// pause over to a newly selected animated color effect.
inline std::string lastEffectKey(int c){return (std::string("last-")+char('a'+activeSlot)+"-")+std::to_string(c);}
inline void chooseEffect(int channel,int mode){
    auto m=Mod::get();
    if(!mode && cfg.mode[channel])m->setSavedValue(lastEffectKey(channel),cfg.mode[channel]);
    if(mode && cfg.mode[channel]==4 && mode!=4)
        m->setSavedValue("pause-"+std::to_string(channel),false);
    if(mode && !cfg.on)m->setSettingValue<bool>("enabled",true);
    m->setSettingValue<std::string>(looks::keys[channel],std::string(looks::modes[mode]));
    reload();
}

// The editor and the Garage swatch show the same saved effect even when
// the game is using a regular colour. Only the swatch enables Chollima.
inline int previewMode(int c){
    return cfg.mode[c]?cfg.mode[c]:cfg.lastMode[c];
}
inline void editEffect(int channel,int mode){
    auto m=Mod::get();
    if(previewMode(channel)==4 && mode!=4)
        m->setSavedValue("pause-"+std::to_string(channel),false);
    m->setSavedValue(lastEffectKey(channel),mode);
    if(cfg.mode[channel])
        m->setSettingValue<std::string>(looks::keys[channel],std::string(looks::modes[mode]));
    reload();
}

inline bool importPhotoFile(int channel,std::filesystem::path const& src){
            auto dest=photoPath(channel);
            auto& photo=photos[channel];
            Ref<CCTexture2D> image;
            ByteVector bytes;
            if(!readPhoto(src,image,&bytes)){
                FLAlertLayer::create("Chollima","Choose a PNG or JPEG up to 32 MB and 8192 pixels per side.","OK")->show();
                return false;
            }
            std::error_code ec;
            if(!std::filesystem::equivalent(src,nativePath(dest.string()),ec) &&
               !geode::utils::file::writeBinarySafe(dest,bytes)){
                FLAlertLayer::create("Chollima","Could not save your photo.","OK")->show();
                return false;
            }
            photo.texture=image;
            photo.tried=true;
            Mod::get()->setSavedValue("pause-"+std::to_string(channel),true);
            photo.phase=0.f;
            editEffect(channel,4);
            return true;
}
#ifdef _WIN32
inline bool importPhoto(int channel){
        auto lib=LoadLibraryW(L"comdlg32.dll");
        if(!lib)return false;
        auto open=reinterpret_cast<decltype(&GetOpenFileNameW)>(GetProcAddress(lib,"GetOpenFileNameW"));
        wchar_t fileName[32768]{};
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=GetActiveWindow();
        dialog.lpstrFilter=L"Images (PNG, JPEG)\0*.png;*.jpg;*.jpeg\0\0";
        dialog.lpstrFile=fileName;
        dialog.nMaxFile=32768;
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
        bool picked=open && open(&dialog);
        FreeLibrary(lib);
        if(!picked)return false;
        return importPhotoFile(channel,std::filesystem::path(fileName));
}
#endif

class ChollimaPanel final : public Popup {
    Track track;
    bool nativeChannel=false;
    CCLabelBMFont* pauseText=nullptr;
    float sliderY(int row) const {return nativeChannel?169.f-29.f*row:143.f-22.f*row;}
    int remembered[slotCount][3]{};
    CCLabelBMFont* motionText=nullptr;
    CCSprite *sample=nullptr,*outline=nullptr;
    CCTexture2D* white=nullptr;
    CCMenuItemSpriteExtra* controls[58]{};
    CCSprite* swatches[12]{};
    CCNode* rims[12]{};
    CCTexture2D* rimTexture=nullptr;
    // The visible face is ~18 units inside a 20-unit sprite. Tuck the
    // inner edge under its black outline, including the rounded corners.
    bool makeRim(){
        constexpr int size=88;
        std::array<unsigned,size*size> data;
        for(int y=0;y<size;++y)for(int x=0;x<size;++x){
            float dx=std::max(0.f,std::abs(x+.5f-size*.5f)-25.f);
            float dy=std::max(0.f,std::abs(y+.5f-size*.5f)-25.f);
            float radius=std::sqrt(dx*dx+dy*dy);
            float coverage=std::clamp(std::min(radius-7.5f,16.5f-radius),0.f,1.f);
            data[y*size+x]=0xffffffu | (unsigned(255*coverage+.5f)<<24);
        }
        rimTexture=new CCTexture2D;
        rimTexture->autorelease();
        return rimTexture->initWithData(data.data(),kCCTexture2DPixelFormat_RGBA8888,size,size,{size,size});
    }
    CCLabelBMFont* slotLabel=nullptr;
    int shownSlot=-1;
    CCScale9Sprite* normal[58]{};
    CCScale9Sprite* selected[58]{};
    Slider* sliders[4]{};
    CCLabelBMFont* values[4]{};
    CCMenuItemSpriteExtra* clearAreas[2]{};
    int stop=-1;
    LayerPalette& palette(){return cfg.palette[channel];}
    void savePalette(){palette().save(activeSlot,channel);}
    unsigned seen=0;
    static constexpr int minimum[]={0,0,20,10}, maximum[]={360,120,300,300};
    void valueLabel(int i,int value){
        constexpr const char* labels[]={"Angle","Speed","Length","Width "};
        constexpr const char* units[]={" deg"," rpm","%","%"};
        auto title=std::string(labels[i])+(i==3?std::to_string(stop+1):"")+"  "+std::to_string(value)+units[i];
        values[i]->setString(title.c_str());
        values[i]->setScale(std::min(.32f,90.f/values[i]->getContentWidth()));
    }
    void capture(CCObject* sender){
        for(int i=0;i<4;i++){
            if(!sliders[i]->isVisible() || (i==3 && stop<0))continue;
            auto v=sliders[i]->getValue();
            int value=int(std::round(v*(maximum[i]-minimum[i])))+minimum[i];
            int old[]={cfg.angle[channel],cfg.speed[channel],cfg.length[channel],stop>=0?palette().weight[stop]:100};
            if(old[i]==value)continue;
            valueLabel(i,value);
            if(i==3){
                rememberPalette();
                palette().weight[stop]=value;
                palette().stops[4*stop+3]=value*.01f;
                seen=++cfg.revision;
                savePalette();
                continue;
            }
            int* fields[]={cfg.angle,cfg.speed,cfg.length};
            fields[i][channel]=value;
            const char* prefixes[]={"angle-","speed-","length-"};
            Mod::get()->setSavedValue(prefixes[i]+std::to_string(channel),value);
        }
    }
    int picking=-1;
    void finishPick(float){
        picking=-1;
        controls[11]->setEnabled(true);
    }
    void pickAfterRelease(float){
#ifdef _WIN32
        if(picking>=0)importPhoto(picking);
        reload();
        repaint();
        scheduleOnce(schedule_selector(ChollimaPanel::finishPick),.35f);
#else
        if(picking<0)return;
        geode::async::spawn(file::pick(file::PickMode::OpenFile,file::FilePickOptions{
            .filters={{"Images",{"*.png","*.jpg","*.jpeg"}}}
        }),[self=Ref<ChollimaPanel>(this),target=picking,look=activeSlot](file::PickResult result){
            if(!self->getParent())return;
            self->finishPick(0);
            if(!result.isOk()){
                FLAlertLayer::create("Chollima","Could not open the system file picker.","OK")->show();
                return;
            }
            if(!result.unwrap() || activeSlot!=look)return;
            importPhotoFile(target,std::filesystem::path(result.unwrap()->string()));
            self->repaint();
        });
#endif
    }

    CCLabelBMFont* note=nullptr;
    CCLabelBMFont* shineText=nullptr;
    CCLabelBMFont* echoLabel=nullptr;
    int confirmReset=0;
    void resetTimeout(float){confirmReset=0;repaint();}
    CCLabelBMFont* blendLabel=nullptr;
    int channel=1; CCLabelBMFont *fadeTurn=nullptr,*fadeText=nullptr;
    static constexpr auto& keys=looks::keys;
    static constexpr auto& names=looks::modes;
    CCSprite* rect(float w,float h){
        auto s=CCSprite::createWithTexture(white);
        s->setScaleX(w/s->getContentWidth());s->setScaleY(h/s->getContentHeight());return s;
    }
    CCLabelBMFont* label(CCNode* parent,const char* text,float x,float y,float scale){
        auto v=CCLabelBMFont::create(text,"bigFont.fnt");v->setScale(scale);
        v->setPosition({x,y});parent->addChild(v,2);return v;
    }
    void button(int id,const char* title,float x,float y,float w,float h){
        auto n=CCSprite::create();n->setContentSize({w,h});
        if(id>=20 && id<32){
            auto swatch=CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
            if(!swatch)swatch=CCSprite::create("GJ_colorBtn_001.png");
            if(swatch && swatch->getContentHeight()>0){
                swatch->setScale(h/swatch->getContentHeight());
            }else swatch=rect(h-2,h-2);
            swatch->setPosition({w/2,h/2});
            auto rim=CCSprite::createWithTexture(rimTexture);
            rims[id-20]=rim;
            rim->setScale(22.f/rim->getContentWidth());
            rim->setPosition({w/2,h/2});
            n->addChild(rim);
            swatches[id-20]=swatch;
            n->addChild(swatch);
        }else{
            // Use the pack's own bevel, outline and fill at native scale.
            auto skin=[&](char const* file){
                auto frame=CCScale9Sprite::create(file);
                auto size=frame->getContentSize();
                float inset=std::min({size.width*.2f,size.height*.2f,(h-1)*.5f,(w-1)*.5f});
                if(inset>0)frame->setCapInsets({inset,inset,size.width-2*inset,size.height-2*inset});
                frame->setContentSize({w,h});
                frame->setPosition({w/2,h/2});
                n->addChild(frame);
                return frame;
            };
            normal[id]=skin("GJ_button_04.png");
            selected[id]=skin("GJ_button_01.png");
        }
        if(title){
            auto l=label(n,title,w/2,h/2,.35f);
            l->setScale(std::min(.355f,(w-6)/l->getContentWidth()));
        }
        auto b=controls[id]=CCMenuItemSpriteExtra::create(n,this,menu_selector(ChollimaPanel::onButton));
        b->setTag(id);b->setPosition({x,y});m_buttonMenu->addChild(b);
    }
    bool editing=false;
    CCLabelBMFont* targetText=nullptr;
    CCSprite* targetColors[12]{};
    void changeRgb(int direction){
        auto m=Mod::get();
        auto suffix="-"+std::to_string(channel);
        auto memory="rgb-last-"+std::to_string(activeSlot)+suffix;
        RgbChoices choices(activeSlot,[m](int i){
            return m->getSavedValue<bool>(looks::prefixFor(i)+"exists",false);
        });
        int current=cfg.target[channel].index;
        int next=direction?choices.step(current,direction):current>=0?-1:
            choices.initial(m->getSavedValue<int>(memory,-1),palette().count,palette().rgb);
        if(next>=0 || current>=0)m->setSavedValue(memory,next>=0?next:current);
        m->setSavedValue("morph"+suffix,next);
        reload();repaint();
    }
    void showRgb(bool show){
        auto& dst=cfg.target[channel];
        controls[54]->setVisible(show);
        controls[55]->setVisible(show);
        targetText->setVisible(show);
        for(auto dot:targetColors)dot->setVisible(false);
        if(!show)return;
        auto title=dst.index==savedRamp::id?std::string("Saved RGB"):dst.index<slotCount?"Slot "+std::to_string(dst.index+1):
            std::string(palettes::get(palettes::presetId(dst.index-slotCount)).name);
        targetText->setString(title.c_str());
        float step=std::min(12.f,70.f/dst.count);
        for(int i=0;i<dst.count;i++){
            auto dot=targetColors[i];
            auto c=dst.stops+4*i;
            dot->setColor({(GLubyte)std::lround(255*c[0]),(GLubyte)std::lround(255*c[1]),(GLubyte)std::lround(255*c[2])});
            dot->setScaleX((step-0.6f)/dot->getContentWidth());
            dot->setPosition({87+(i-(dst.count-1)*.5f)*step,66});
            dot->setVisible(true);
        }
    }
    int seed=-1,seedChannel=-1,cachedSeed=-1,cachedChoice=-2;
    harmony::Snapshot previous[slotCount][3]{};
    CCSprite* tiles[6]{};
    CCSprite* seedDot=nullptr;
    void rememberPalette(){
        previous[activeSlot][channel].capture(palette().count,stop,[this](int i,int& color,int& width){
            color=palette().rgb[i];
            width=palette().weight[i];
        });
    }
    void matchControls(float y){
        button(53,"Palettes",205,y-25,78,20);
        button(52,"RGB",388,y,44,21);
        button(54,"Prev",30,72,34,19);
        button(55,"Next",144,72,34,19);
        targetText=label(m_buttonMenu,"",87,76,.28f);
        for(auto& dot:targetColors){
            dot=rect(6,5);
            m_mainLayer->addChild(dot,2);
        }
        button(51,"Done",366,272,84,18);
        button(50,"Presets",288,y-25,78,20);
        float top=186.f;
        button(42,nullptr,244,top,156,21);
        label(controls[42]->getNormalImage(),"Pick Color",89,10.5f,.34f);
        seedDot=rect(13,13);
        seedDot->setPosition({16,10.5f});
        static_cast<CCNode*>(controls[42]->getNormalImage())->addChild(seedDot,2);
        button(43,"Undo",369,top,82,21);
        for(int i=0;i<6;i++){
            auto tile=tiles[i]=CCSprite::create();
            auto frame=CCSprite::create();
            frame->setContentSize({harmony::w,harmony::h});
            tile->setPosition({harmony::w*.5f,harmony::h*.5f});
            frame->addChild(tile);
            auto item=controls[44+i]=CCMenuItemSpriteExtra::create(frame,this,menu_selector(ChollimaPanel::onButton));
            item->setTag(44+i);
            item->setPosition({205.f+83.f*(i%3),top-39.f*(1+i/3)});
            m_buttonMenu->addChild(item);
        }
    }
    void paintMatches(bool gradient){
        bool show=gradient;
        
        for(int i=42;i<50;i++)controls[i]->setVisible(show);
        controls[43]->setEnabled(previous[activeSlot][channel].count>0);
        controls[43]->setOpacity(previous[activeSlot][channel].count?255:120);
        if(!show)return;
        if(seedChannel!=channel || seed<0){
            seedChannel=channel;
            seed=pickedColor[channel];
            if(seed<0){
                seed=palette().rgb[std::max(stop,0)];
                if(palette().count==6 && seed==defaults[0])seed=0xff398f;
            }
        }
        auto ramps=harmony::match(seed);
        int chosen=-1;
        if(palette().count==3){
            harmony::Ramp current;
            for(int j=0;j<3;j++)current[j]=palette().rgb[j];
            for(int i=0;i<6;i++)if(current==ramps[i])chosen=i;
        }
        if(cachedSeed==seed && cachedChoice==chosen)return;
        seedDot->setColor({(GLubyte)(seed>>16),(GLubyte)(seed>>8),(GLubyte)seed});
        for(int i=0;i<6;i++){
            auto pixels=harmony::preview(ramps[i],i==chosen);
            auto tex=new CCTexture2D;
            constexpr int w=harmony::w*harmony::scale,h=harmony::h*harmony::scale;
            if(tex->initWithData(pixels.data(),kCCTexture2DPixelFormat_RGBA8888,w,h,{w,h})){
                auto tile=tiles[i];
                tile->setTexture(tex);
                tile->setTextureRect({0,0,tex->getContentSize().width,tex->getContentSize().height});
                tile->setScale(harmony::w/tile->getContentWidth());
            }
            tex->release();
        }
        cachedSeed=seed;cachedChoice=chosen;
    }
    struct PresetState {
        int length=0, morph=-1;
        bool hard=false,fade=false;
    } beforePreset[slotCount][3]{};
    void applyPreset(int index){
        if(index>=100 || index<0){
            bool colors=index<0;
            auto names=userStyles::names(colors);
            int i=colors?-1-index:index-100;
            if(i>=int(names.size()))return;
            auto data=userStyles::read(names[i],colors);
            if(!userStyles::valid(data))return;
            rememberPalette();
            userStyles::restore(data,channel,colors);
            stop=-1;
            if(!colors){
                editEffect(channel,data[0]);
                Mod::get()->setSavedValue("pause-"+std::to_string(channel),bool(data[6]));
            }
            reload();
            seed=palette().rgb[0];seedChannel=channel;
            repaint();return;
        }
        if(index==20){stop=-1;repaint();return;}
        if(index==9){editing=true;confirmReset=0;repaint();return;}
        if(index>=10 && index<19){
            auto& style=styles::all[index-10];
            auto m=Mod::get();
            auto suffix="-"+std::to_string(channel);
            m->setSavedValue("angle"+suffix,style.angle);
            m->setSavedValue("speed"+suffix,style.speed);
            m->setSavedValue("length"+suffix,style.length);
            m->setSavedValue("pause"+suffix,false);
            m->setSavedValue("reverse"+suffix,style.reverse);
            m->setSavedValue("hard"+suffix,false);
            m->setSavedValue("fade"+suffix,false);
            m->setSavedValue(shineKey(activeSlot,channel),style.shine);
            editEffect(channel,style.mode);
            repaint();return;
        }
        if(index<0 || index>=9)return;
        auto p=palettes::get(index);
        auto m=Mod::get();
        auto suffix="-"+std::to_string(channel);
        rememberPalette();
        auto& old=beforePreset[activeSlot][channel];
        if(!old.length)old={cfg.length[channel],cfg.target[channel].index,cfg.hard[channel],cfg.fade[channel]};
        palette().count=p.count;
        for(int i=0;i<p.count;i++){
            palette().rgb[i]=p.colors[i];
            palette().weight[i]=100;
        }
        savePalette();
        m->setSavedValue("morph"+suffix,-1);
        m->setSavedValue("length"+suffix,100);
        m->setSavedValue("hard"+suffix,false);
        m->setSavedValue("fade"+suffix,false);
        stop=-1;seed=p.colors[0];seedChannel=channel;
        reload();repaint();
    }
    void matchAction(int id){
        auto m=Mod::get();
        
        if(id==42){
            auto pick=ColorPickPopup::create(ccColor3B{(GLubyte)(seed>>16),(GLubyte)(seed>>8),(GLubyte)seed});
            pick->setCallback([self=Ref<ChollimaPanel>(this)](ccColor4B const& c){
                self->seed=(int(c.r)<<16)|(int(c.g)<<8)|int(c.b);
                pickedColor[self->channel]=self->seed;
                self->repaint();
            });
            pick->show();return;
        }
        if(id==43){
            auto& old=previous[activeSlot][channel];
            if(!old.count)return;
            auto& saved=beforePreset[activeSlot][channel];
            if(saved.length){
                auto suffix="-"+std::to_string(channel);
                m->setSavedValue("length"+suffix,saved.length);
                m->setSavedValue("morph"+suffix,saved.morph);
                m->setSavedValue("hard"+suffix,saved.hard);
                m->setSavedValue("fade"+suffix,saved.fade);
                saved={};
            }
            palette().count=old.count;
            old.restore(stop,[this](int i,int color,int width){
                palette().rgb[i]=color;
                palette().weight[i]=width;
            });
        }else if(id>=44 && id<50){
            rememberPalette();
            auto ramp=harmony::match(seed)[id-44];
            for(int i=0;i<3;i++){
                palette().rgb[i]=ramp[i];
                palette().weight[i]=100;
            }
            palette().count=3;
            stop=-1;
        }
        savePalette();
        reload();repaint();
    }

    void repaint(){
        seen=cfg.revision;
        if(shownSlot!=activeSlot){
            shownSlot=activeSlot;seed=-1;editing=false;
            stop=-1;confirmReset=0;
            slotLabel->setString(("Slot "+std::to_string(activeSlot+1)).c_str());
        }
        if(stop>=palette().count)stop=-1;
        int fields[]={cfg.angle[channel],cfg.speed[channel],cfg.length[channel],stop>=0?palette().weight[stop]:100};
        for(int i=0;i<4;i++){
            sliders[i]->setValue(float(fields[i]-minimum[i])/(maximum[i]-minimum[i]));
            sliders[i]->updateBar();
            valueLabel(i,fields[i]);
        }
        int mode=previewMode(channel);
        bool gradient=effectTabs::gradient(mode);
        bool echo=mode==7,metal=mode==8;
        int shape=metal?56:echo?10:effectTabs::circular(mode)?5:4;
        bool motion=effectTabs::animated(mode);
        if(!gradient)editing=false;
        bool adjust=gradient && !editing;
        bool colors=editing;
        bool morph=gradient && cfg.target[channel].count;
        controls[52]->setVisible(adjust);
        showRgb(adjust && morph);
        for(int i:{0,1,2,7,9,34,38})if(controls[i])controls[i]->setVisible(!editing);

        slotLabel->setVisible(!editing);
        controls[50]->setVisible(adjust);
        controls[53]->setVisible(adjust);
        controls[51]->setVisible(editing);
        float side=nativeChannel?144.f:128.f;
        if(adjust && morph)side=nativeChannel?132.f:112.f;
        sample->setScale(side/sample->getContentWidth());
        sample->setPosition({87.f,adjust && morph?(nativeChannel?155.f:144.f):(nativeChannel?143.f:129.f)});
        outline->setVisible(!effectTabs::circular(mode));
        outline->setPosition(sample->getPosition());
        outline->setScale((side+2.f)/outline->getContentWidth());
        if(gradient)remembered[activeSlot][channel]=mode;

        for(int i=0;i<58;i++)if(normal[i]){
            bool sel=i==channel || (i==52 && morph) || (gradient ? (i==9 || i==shape || (i==8 && motion && !echo && !metal)) : (i==mode+3))
                     || (mode==4 && i==(cfg.rotate[channel]?33:37)) || (i==15 && cfg.fade[channel])
                     || (i==12 && confirmReset) || (i==32 && cfg.hard[channel])
                     || (i==18 && cfg.back[channel]) || (i==19 && cfg.paused[channel]);
            normal[i]->setVisible(!sel);
            selected[i]->setVisible(sel);
        }
        for(int i=0;i<12;i++){
            auto c=palette().stops+4*i;
            controls[20+i]->setVisible(i<palette().count);
            swatches[i]->setColor({(GLubyte)(255*c[0]),(GLubyte)(255*c[1]),(GLubyte)(255*c[2])});
            controls[20+i]->setPositionX(215.f+(i-(palette().count-1)*.5f)*27);
        }
        for(int i=0;i<12;i++)rims[i]->setVisible(i==stop);
        float offset=27.f*(palette().count+1)*.5f;
        controls[13]->setPositionX(215.f-offset);
        controls[14]->setPositionX(215.f+offset);

        bool active=mode!=0;
        bool texture=mode==4;
        bool moving=active && (morph || (mode!=5 && mode!=6));
        bool useful[]={active,moving,mode==1 || texture || mode==5 || echo || metal,active && !texture && stop>=0};
        paintMatches(editing);
        if(gradient && !adjust)for(auto& enabled:useful)enabled=false;
        int slotIndex=0;
        for(int i=0;i<4;i++){
            if(useful[i]){
                float x=166,y=gradient?(nativeChannel?149.f-24.f*slotIndex:131.f-19.f*slotIndex):sliderY(slotIndex);
                values[i]->setPosition({x+45,y});
                sliders[i]->setPosition({x+173,y});
                ++slotIndex;
            }
            values[i]->setVisible(useful[i]);
            sliders[i]->setVisible(useful[i]);
        }
        controls[39]->setVisible(adjust && metal);
        controls[57]->setVisible(adjust && metal);
        shineText->setVisible(adjust && metal);
        shineText->setString(cfg.shine[channel]==1?"Soft":cfg.shine[channel]==2?"Polished":"Mirror");
        for(int i:{4,5,10,56})controls[i]->setVisible(adjust);
        controls[8]->setVisible(adjust && !echo && !metal);

        motionText->setVisible(adjust && !echo && !metal);
        motionText->setString(motion?"Animated":"Static");
        note->setString(texture?"PNG or JPEG":echo?
            (cfg.pinned[channel]?"Saved imprint":"Live preview"):
            "Original game color");
        note->setPosition({echo || texture?337.f:288.f,(nativeChannel?207.f:178.f)-(echo?25.f:0.f)});
        note->setScale(std::min(.34f,138.f/note->getContentWidth()));
        if(colors){
            note->setString("Gradient Colors");
            note->setScale(.45f);
            note->setPosition({215,238});
        }
        note->setVisible(!gradient || colors);
        controls[36]->setVisible(adjust && echo);
        echoLabel->setVisible(adjust && echo);
        echoLabel->setString(cfg.pinned[channel]?"Live":"Imprint");
        controls[11]->setVisible(texture);
        controls[12]->setVisible(colors);
        bool square=adjust && mode==5 && !cfg.hard[channel];
        controls[32]->setVisible(adjust);
        blendLabel->setVisible(adjust);
        auto soft=cfg.softness[channel];
        blendLabel->setString(!soft?"Hard":soft==100?"Smooth":("Soft "+std::to_string(soft)+"%").c_str());
        controls[18]->setVisible(moving && mode!=5 && mode!=6 && (!gradient || adjust));
        controls[19]->setPositionX(square?369:270);
        pauseText->setPositionX(square?369:270);controls[19]->setVisible(moving && (!gradient || adjust));
        pauseText->setVisible(moving && (!gradient || adjust));
        pauseText->setString(cfg.paused[channel]?"Resume":"Pause");
        controls[33]->setVisible(texture);
        controls[37]->setVisible(texture);
        for(int j=15;j<=17;j++)controls[j]->setVisible(square);
        fadeTurn->setVisible(square);fadeText->setVisible(square);
        fadeText->setString(cfg.fade[channel]?"White Fade ON":"White Fade OFF");
        fadeTurn->setString(("Fade "+std::to_string(cfg.fadeAngle[channel])).c_str());

        for(int i=0;i<palette().count;i++)controls[20+i]->setVisible(gradient);
        // Empty space to either side clears selection without covering a button.
        float freeWidth=215.f-offset-16.f;
        for(int i=0;i<2;++i){
            clearAreas[i]->setContentSize({freeWidth,22.f});
            clearAreas[i]->setPosition({i?430.f-freeWidth/2:freeWidth/2,21.f});
            clearAreas[i]->setVisible(gradient && stop>=0);
        }
        controls[13]->setVisible(gradient && stop>=0 && palette().count>2);
        controls[14]->setVisible(gradient && palette().count<12);
        track.clear();track.form=-1;track.add(sample,channel,false);
        sample->setVisible(true);
    }
    void onClose(CCObject* sender) override {
        if(Mod::get()->saveData().isErr())
            Notification::create("Could not save Chollima settings",NotificationIcon::Error)->show();
        Popup::onClose(sender);
    }
    void tick(float){if(seen!=cfg.revision)repaint();}
    void onButton(CCObject* sender){
        int id=static_cast<CCNode*>(sender)->getTag();
        auto m=Mod::get();
        if(id==58){stop=-1;repaint();return;}
        if(id==39){
            // Exact reference frame. Resume animates the original Echo wave.
            applyPreset(10);
            applyPreset(7);
            palette().rgb[0]=0x494949;
            savePalette();
            metal::phase[channel]=0.f;
            m->setSavedValue("pause-"+std::to_string(channel),true);
            reload();repaint();return;
        }
        if(id==57){
            m->setSavedValue(shineKey(activeSlot,channel),1+cfg.shine[channel]%3);
            reload();repaint();return;
        }
        if(id==56){editEffect(channel,effectTabs::change(id,previewMode(channel),0));repaint();return;}
        if(id==53 || id==50){
            SlotPicker::presets(channel,id==50,[self=Ref<ChollimaPanel>(this)](int i){self->applyPreset(i);});
            return;
        }
        if(id==52 || id==54 || id==55){
            changeRgb(id==52?0:id==54?-1:1);
            return;
        }
        if(id==51){
            editing=false;
            confirmReset=0;
            repaint();return;
        }
        if(id>=40){matchAction(id);return;}
        if(id<3){channel=id;stop=-1;confirmReset=0;}
        else if(id==7 && !photoPath(channel).exists() && (activeSlot || !(m->getConfigDir()/"layer.png").exists())){
            if(picking<0){picking=channel;controls[11]->setEnabled(false);scheduleOnce(schedule_selector(ChollimaPanel::pickAfterRelease),.12f);}
            return;
        }
        else if(id<=10)editEffect(channel,effectTabs::change(id,previewMode(channel),remembered[activeSlot][channel]));
        else if(id==38){
            if(picking<0)SlotPicker::open(channel,[self=Ref<ChollimaPanel>(this)]{self->repaint();});
            return;
        }
        else if(id==36){
            if(cfg.pinned[channel])m->setSavedValue("pinned-"+std::to_string(channel),false);
            else saveImprint(channel);
        }
        else if(id==33 || id==37){
            auto suffix="-"+std::to_string(channel);
            m->setSavedValue("photo-rotate"+suffix,id==33);
            m->setSavedValue("pause"+suffix,false);
            if(!cfg.speed[channel])m->setSavedValue("speed"+suffix,40);
        }

        else if(id==34){geode::openSettingsPopup(m);return;}
        else if(id==13 || id==14){
            rememberPalette();
            stop=palette().resizeByOne(id==14,stop);
            savePalette();
        }
        else if(id==11){
            if(picking>=0)return;
            picking=channel;
            controls[11]->setEnabled(false);
            scheduleOnce(schedule_selector(ChollimaPanel::pickAfterRelease),.12f);
            return;
        }
        else if(id==12){
            if(!confirmReset){
                confirmReset=1;
                scheduleOnce(schedule_selector(ChollimaPanel::resetTimeout),2.f);
                Notification::create("Tap again to reset colors",NotificationIcon::None,1.5f)->show();
                repaint();return;
            }
            confirmReset=0;
            unschedule(schedule_selector(ChollimaPanel::resetTimeout));
            rememberPalette();
            for(int i=0;i<12;i++){
                palette().rgb[i]=defaults[i];
                palette().weight[i]=100;
            }
            palette().count=6;stop=-1;
            savePalette();
        }
        else if(id==15)m->setSavedValue("fade-"+std::to_string(channel),!cfg.fade[channel]);
        else if(id==16 || id==17)m->setSavedValue("fade-angle-"+std::to_string(channel),(cfg.fadeAngle[channel]+(id==16?345:15))%360);
        else if(id==18)m->setSavedValue("reverse-"+std::to_string(channel),!cfg.back[channel]);
        else if(id==19)m->setSavedValue("pause-"+std::to_string(channel),!cfg.paused[channel]);
        else if(id==32){
            BlendPanel::open(channel,previewMode(channel)==8,[self=Ref<ChollimaPanel>(this)]{self->repaint();});
            return;
        }
        else if(id>=20 && id<32){
            if(stop!=id-20){stop=id-20;repaint();return;}
            
            auto pick=ColorPickPopup::create(swatches[id-20]->getColor());
            pick->setCallback([id,self=Ref<ChollimaPanel>(this)](ccColor4B const& c){
                self->rememberPalette();
                self->seed=int(c.r)*65536+int(c.g)*256+c.b;
                pickedColor[self->channel]=self->seed;
                
                self->palette().rgb[id-20]=self->seed;
                self->savePalette();
                reload();
            });
            pick->show();return;
        }
        reload();repaint();
    }
    bool setup(){
        if(!Popup::init(430,290,"GJ_square02.png"))return false;
        auto tex=new CCTexture2D;
        unsigned int pixels[16];for(auto& p:pixels)p=0xffffffff;
        if(!tex->initWithData(pixels,kCCTexture2DPixelFormat_RGBA8888,4,4,{4,4})){tex->release();return false;}
        white=tex;tex->autorelease();
        if(!makeRim())return false;
        setTitle("Chollima","goldFont.fnt",.55f,18);
        button(34,"Settings",74,272,86,18);
        button(38,nullptr,367,272,86,18);
        slotLabel=label(m_buttonMenu,"",367,272,.32f);
        if(!nativeChannel)for(int i=0;i<3;i++)button(i,i==0?"Color 1":i==1?"Color 2":"Glow",83+i*132,245,126,22);

        // A single row of families. Only Gradient needs shape and motion controls.
        float row=nativeChannel?244.f:215.f;
        float y=nativeChannel?207.f:178.f;
        button(7,"Photo",116,row,192,23);
        button(9,"Gradient",314,row,192,23);
        float side=nativeChannel?144.f:128.f;
        CCPoint center=nativeChannel?CCPoint{87,143}:CCPoint{85,129};
        outline=rect(side+2,side+2);
        outline->setColor({0,0,0});
        m_mainLayer->addChild(outline,0);
        sample=rect(side,side);sample->setPosition(center);m_mainLayer->addChild(sample,1);
        button(4,"Square",189,y,48,21);
        button(5,"Circle",240,y,46,21);
        button(10,"Echo",289,y,44,21);
        button(56,"Metal",338,y,46,21);
        button(39,"Original",369,47,84,19);
        button(57,nullptr,371,y-25,78,20);
        shineText=label(m_buttonMenu,"",371,y-25,.30f);
        button(8,nullptr,371,y-25,78,20);

        motionText=label(m_buttonMenu,"Animated",371,y-25,.30f);
        button(36,nullptr,371,y-25,78,20);
        echoLabel=label(m_buttonMenu,"Imprint",371,y-25,.30f);
        matchControls(y);
        button(11,"New Photo",212,y,92,21);
        note=label(m_mainLayer,"",337,y,.32f);
        for(int i=0;i<4;i++){
            values[i]=label(m_mainLayer,"",211,sliderY(i),.31f);
            auto slider=sliders[i]=Slider::create(this,menu_selector(ChollimaPanel::capture),.62f);
            slider->setPosition({339,sliderY(i)});
            m_mainLayer->addChild(slider,4);
        }
        button(32,nullptr,64,47,90,19);
        blendLabel=label(m_buttonMenu,"Smooth",64,47,.32f);
        button(18,"Reverse",167,47,95,19);
        button(19,nullptr,270,47,95,19);
        pauseText=label(m_buttonMenu,"Pause",270,47,.32f);
        button(33,"Rotate",64,47,90,19);
        button(37,"Scroll",369,47,84,19);
        button(12,"Reset",369,47,84,19);
        button(15,nullptr,167,47,95,19);
        fadeText=label(m_buttonMenu,"White Fade OFF",167,47,.26f);
        button(16,"-",232,47,19,19);button(17,"+",308,47,19,19);
        fadeTurn=label(m_mainLayer,"Fade 0",270,47,.23f);
        for(auto& area:clearAreas){
            area=CCMenuItemSpriteExtra::create(rect(1,1),this,menu_selector(ChollimaPanel::onButton));
            area->getNormalImage()->setVisible(false);
            area->setTag(58);
            m_buttonMenu->addChild(area);
        }
        button(13,"-",31,21,23,20);button(14,"+",399,21,23,20);
        for(int i=0;i<12;i++)button(20+i,nullptr,0,21,24,20);
        repaint();schedule(schedule_selector(ChollimaPanel::tick),.2f);return true;
    }
public:
    static ChollimaPanel* create(int startChannel=-1){
        auto panel=new ChollimaPanel;
        if(startChannel>=0 && startChannel<3){panel->nativeChannel=true;panel->channel=startChannel;}
        if(panel->setup()){panel->autorelease();return panel;}
        delete panel;return nullptr;
    }
};







