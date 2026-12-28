#pragma once
class MyPresets final : public Popup {
    bool colors=false;
    int channel=0,page=0;
    std::function<void(int)> apply;
    userStyles::Names names;
    TextInput* input=nullptr;
    CCMenuItemSpriteExtra *load[6]{},*remove[6]{},*prev=nullptr,*next=nullptr;
    CCLabelBMFont *labels[6]{},*info=nullptr;
    CCMenuItemSpriteExtra* button(int id,char const* title,float x,float y,float w,CCLabelBMFont** out=nullptr){
        auto bg=CCScale9Sprite::create("GJ_button_04.png");
        bg->setContentSize({w,28});
        auto face=CCSprite::create();
        face->setContentSize({w,28});
        bg->setPosition({w/2,14});face->addChild(bg);
        auto label=CCLabelBMFont::create(title,"bigFont.fnt");
        label->setScale(.32f);label->setPosition({w/2,14});face->addChild(label,1);
        if(out)*out=label;
        auto item=CCMenuItemSpriteExtra::create(face,this,menu_selector(MyPresets::action));
        item->setTag(id);item->setPosition({x,y});m_buttonMenu->addChild(item);
        return item;
    }
    void refresh(){
        int last=names.empty()?0:int(names.size()-1)/6;
        page=std::clamp(page,0,last);
        for(int i=0;i<6;++i){
            int index=6*page+i;
            bool filled=index<int(names.size());
            load[i]->setVisible(filled);remove[i]->setVisible(filled);
            if(!filled)continue;
            labels[i]->setString(names[index].c_str());
            labels[i]->setScale(std::min(.32f,106.f/std::max(1.f,labels[i]->getContentWidth())));
        }
        prev->setVisible(page>0);next->setVisible(page<last);
        info->setPositionY(names.empty()?91.f:22.f);
        auto title=names.empty()?std::string("Enter a name and tap Save"):
            "Page "+std::to_string(page+1)+" / "+std::to_string(last+1);
        info->setString(title.c_str());
    }
    void storeStyle(std::string const& name){
        auto m=Mod::get();
        auto it=std::find(names.begin(),names.end(),name);
        page=int(it-names.begin())/6;
        if(it==names.end())names.push_back(name);
        m->setSavedValue(userStyles::key(name,colors),userStyles::capture(channel));
        m->setSavedValue(colors?userStyles::paletteList:userStyles::listKey,names);
        input->setString("");refresh();
    }
    void action(CCObject* sender){
        int id=static_cast<CCNode*>(sender)->getTag();
        if(id==13 || id==14){page+=id==13?-1:1;refresh();return;}
        if(id==15){
            auto hex=geode::utils::clipboard::read();
            auto p=cfg.palette[channel];
            p.count=0;
            auto fail=[](){Notification::create("Use 2-12 colors like #FF0000 #00FFFF",NotificationIcon::None)->show();};
            if(hex.size()>256)return fail();
            for(size_t i=0;i<hex.size();){
                if(hex[i]==' '||hex[i]==','||hex[i]==10||hex[i]==13){++i;continue;}
                if(hex[i]=='#')++i;
                if(p.count==12 || i+6>hex.size())return fail();
                int rgb=0;
                for(int j=0;j<6;++j){
                    char v=hex[i++];
                    int n=v>='0'&&v<='9'?v-'0':v>='a'&&v<='f'?v-'a'+10:v>='A'&&v<='F'?v-'A'+10:-1;
                    if(n<0)return fail();
                    rgb=rgb*16+n;
                }
                p.rgb[p.count]=rgb;p.weight[p.count++]=100;
            }
            if(p.count<2)return fail();
            p.save(activeSlot,channel);reload();apply(-1);onClose(nullptr);return;
        }
        if(id==12){
            auto name=input->getString();
            if(name.find_first_not_of(' ')==std::string::npos){
                Notification::create("Enter a name",NotificationIcon::None)->show();return;
            }
            name=name.substr(name.find_first_not_of(' '),name.find_last_not_of(' ')-name.find_first_not_of(' ')+1);
            if(std::find(names.begin(),names.end(),name)==names.end()){storeStyle(name);return;}
            createQuickPopup("Replace preset?","Replace "+name+" with the current settings?","Cancel","Replace",
                [self=Ref<MyPresets>(this),name](FLAlertLayer*,bool yes){if(yes)self->storeStyle(name);});
            return;
        }
        int index=page*6+id%6;
        if(index>=int(names.size()))return;
        if(id<6){apply(index);onClose(nullptr);return;}
        createQuickPopup("Delete preset?","Delete "+names[index]+"?","Cancel","Delete",
            [self=Ref<MyPresets>(this),index](FLAlertLayer*,bool yes){
                if(!yes)return;
                auto m=Mod::get();
                m->getSaveContainer().erase(userStyles::key(self->names[index],self->colors));
                self->names.erase(self->names.begin()+index);
                m->setSavedValue(self->colors?userStyles::paletteList:userStyles::listKey,self->names);
                self->refresh();
            });
    }
    bool setup(){
        if(!Popup::init(360,222,"GJ_square02.png"))return false;
        setTitle(colors?"My Palettes":"My Presets","goldFont.fnt",.55f,18);
        if(colors)button(15,"Paste HEX",293,167,96);
        input=TextInput::create(colors?146.f:216.f,colors?"Palette name":"Preset name");
        input->setFilter("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-");
        input->setMaxCharCount(18);
        input->setPosition({colors?92.f:127.f,167});m_mainLayer->addChild(input,2);
        button(12,"Save",colors?205.f:291.f,167,colors?68.f:98.f);
        for(int i=0;i<6;++i){
            float x=80.f+166*(i%2),y=126.f-34*(i/2);
            load[i]=button(i,"Preset",x,y,120,&labels[i]);
            remove[i]=button(i+6,"-",x+79,y,28);
        }
        prev=button(13,"Prev",53,22,70);
        next=button(14,"Next",307,22,70);
        info=CCLabelBMFont::create("","bigFont.fnt");info->setScale(.32f);
        info->setPosition({180,22});m_mainLayer->addChild(info,2);
        names=userStyles::names(colors);refresh();return true;
    }
public:
    static void open(int c,std::function<void(int)> callback,bool palettes){
        auto p=new MyPresets;
        p->colors=palettes;p->channel=c;p->apply=std::move(callback);
        if(!p->setup()){delete p;return;}
        p->autorelease();p->show();
    }
};
