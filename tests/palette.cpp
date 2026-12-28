#include <fstream>
#include "EffectTabs.hpp"
#include <cassert>
#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstddef>
int pickedColor[3]={-1,-1,-1};
struct GameManager{
    struct RGB{int r,g,b;};
    RGB colorForIdx(int i){return {i,10,30};}
    bool glow=true;
    static GameManager* sharedState(){static GameManager gm;return &gm;}
    bool getPlayerGlow(){return glow;}
};
struct CCPoint{float x,y;};
struct Size{float width,height;};
struct CCObject{virtual ~CCObject(){}};
struct CCNode:CCObject{
    CCNode* parent=nullptr; CCNode* getParent(){return parent;} CCPoint getPosition(){return pos;} bool isVisible(){return visible;} int tag=-1;bool visible=true;Size size{1,1};CCPoint pos{};
    std::vector<CCNode*> children;
    void setID(std::string){}
    float scale=1;void setScale(float v){scale=v;}float getScaleX(){return scale;}
    void setContentSize(Size s){size=s;}
    void setPosition(CCPoint p){pos=p;}
    void setTag(int t){tag=t;}
    int getTag(){return tag;}
    void addChild(CCNode* n,int z=0){n->parent=this;children.push_back(n);}
    void setVisible(bool b){visible=b;}
    float getContentWidth(){return size.width;}
    CCPoint convertToNodeSpace(CCPoint p){return p;}
    CCPoint convertToWorldSpace(CCPoint p){return p;}
};
auto operator""_spr(const char* s,size_t){return s;}
struct CCTexture2D{
    void autorelease(){}
    bool initWithData(void*,int,int,int,Size){return true;}
};
constexpr int kCCTexture2DPixelFormat_RGBA8888=0;
struct CCSprite:CCNode{
    static CCSprite* create(){return new CCSprite;}
    std::string frame;
    static CCSprite* createWithSpriteFrameName(const char* key){auto s=create();s->frame=key;return s;}
    static CCSprite* createWithTexture(CCTexture2D*){return create();}
};
struct Track{
    int form=0,bound=-1;
    void clear(){bound=-1;}
    void add(CCSprite* s,int channel,bool menu){assert(s && !menu);bound=channel;}
};
struct CCLabelBMFont:CCNode{
    static CCLabelBMFont* create(const char*,const char*){return new CCLabelBMFont;}
};
struct CCMenuItemSpriteExtra:CCNode{
    static auto create(CCSprite* s,CCNode*,int){return s;}
};
struct CCDirector{
    static CCDirector* sharedDirector(){static CCDirector d;return &d;}
    Size getWinSize(){return {569,320};}
};
struct CCArray:std::vector<CCObject*>{
    size_t count(){return size();}
    CCObject* objectAtIndex(int i){return at(i);}
};
template<class T>auto& CCArrayExt(CCArray* a){return *a;}
template<class T>T typeinfo_cast(CCObject* o){return dynamic_cast<T>(o);}
struct CCMenu:CCNode{static CCMenu* create(){return new CCMenu;}};
enum class IconType{Ball};
struct SimplePlayer:CCNode{
    int tint[2]={255,255};
    void setColor(GameManager::RGB rgb){tint[0]=rgb.r;}
    void setSecondColor(GameManager::RGB rgb){tint[1]=rgb.r;}
};
struct ChollimaPreview:SimplePlayer{bool ball=false;void bindMenuIcon(){} void bindLayers(IconType){ball=true;}};
struct CharacterColorPage:CCNode{
    struct Toggler:CCNode{
        void activate(){auto gm=GameManager::sharedState();gm->glow=!gm->glow;}
    }*m_glowToggler=new Toggler;
    void toggleGlow(CCObject*){m_glowToggler->activate();}
    int m_colorMode=0;
    CCArray* m_cursors=new CCArray;
    struct Dict{CCObject* objectForKey(int){return nullptr;}}*m_colorButtons=nullptr;
    int selected=12,infoCount=0;
    int activeColorForMode(int){return selected;}
    void onPlayerColor(CCObject* o){
        int id=static_cast<CCNode*>(o)->tag;
        if(id==99)return;
        if(id==selected){++infoCount;return;}
        selected=id;
        static_cast<CCNode*>(m_cursors->at(0))->setPosition({float(id),34});
    }
    CCArray* m_playerObjects=nullptr;
    CCArray* m_modeButtons=new CCArray;
    CCMenu* m_buttonMenu=new CCMenu;
    CCNode* m_mainLayer=new CCNode;
    bool init(){return true;}
    void onMode(CCObject* o){m_colorMode=static_cast<CCNode*>(o)->tag;}
    void updateIconColors(){}
    void schedule(int,float){}
    void scheduleOnce(int,float){}
};
int opened=-1;struct ChollimaPanel{static ChollimaPanel* create(int i){opened=i;return nullptr;}void show(){}};
#define menu_selector(x) 0
#define schedule_selector(x) 0
struct Config{bool on=true; int mode[3]={0,2,0},lastMode[3]={2,2,2};bool paused[3]{};}cfg;
namespace looks{
constexpr char const* keys[]={"0","1","2"};
constexpr char const* modes[]={"0","1","2","3","4","5","6","7","8"};
}
int activeSlot=0;struct Mod{
 int last[3]={}; template<typename T>T getSavedValue(std::string k,T value){int n=last[k.back()-48]; return n?n:value;}
 static Mod* get(){static Mod m;return &m;}
 template<typename T>void setSavedValue(std::string k,T value){if constexpr(std::is_same_v<T,bool>)cfg.paused[k.back()-'0']=value;else last[k.back()-48]=value;}
 template<typename T>void setSettingValue(std::string k,T v){
    if constexpr(std::is_same_v<T,bool>)cfg.on=v;
    else cfg.mode[k[0]-'0']=v[0]-'0';
 }
};
void reload(){
    for(int c=0;c<3;c++)cfg.lastMode[c]=Mod::get()->last[c]?Mod::get()->last[c]:2;
}
#include "EffectSelection.hpp"
int imported=-1;
bool importPhoto(int c){imported=c;cfg.paused[c]=true;chooseEffect(c,4);return true;}
#define $modify(Name, Base) Name : public Base
#define CHOLLIMA_TEST_PAGE
#include "PaletteBar.hpp"
#undef CHOLLIMA_TEST_PAGE
#undef $modify
int main(){
    using namespace effectTabs;
    for(int m:{1,2,5,6}){
        assert(gradient(m));
        assert(change(8,change(8,m,m),m)==m);
        assert(change(4,m,m)==(animated(m)?1:5));
        assert(change(5,m,m)==(animated(m)?2:6));
        assert(change(10,m,m)==7);
        assert(!gradient(3) && migrate(3)==1 && change(6,m,m)==m);
        for(int id:{3,7}){
            int other=change(id,m,m);
            assert(other==id-3 && !gradient(other));
            assert(change(9,other,m)==m);
        }
    }
    assert(gradient(8) && animated(8) && change(56,1,1)==8 && change(9,4,8)==8);
    assert(gradient(7) && change(9,7,1)==7 && change(9,4,7)==7 && change(9,0,7)==7);
    assert(change(4,7,7)==1 && change(5,7,7)==2 && change(8,7,7)==7);
    assert(change(9,0,0)==1);
    std::cout<<"Photo, Gradient variants, legacy mode migration, Echo and Off passed\n";
#ifdef GEODE_IS_ANDROID
    for(int base:{0,1}){
        ChollimaPalette p;p.m_colorMode=base;
        for(int i=0;i<3;i++){auto n=new CCNode;n->setTag(i+base);p.m_modeButtons->push_back(n);cfg.mode[i]=0;}
        cfg.on=true;
        CCSprite cursor;CCNode unrelated;unrelated.setVisible(false);
        cursor.setContentSize({38,38});cursor.setScale(.65f);
        p.m_cursors->push_back(&cursor);p.m_cursors->push_back(&unrelated);
        assert(p.init());
        auto outline=p.m_fields->outline;
        assert(outline && !outline->isVisible());
        assert(outline->frame=="GJ_select_001.png");
        assert(outline->getContentWidth()*outline->getScaleX()==38.f*.65f);
        assert(outline->parent->children.back()==outline);
        assert(outline->pos.x==10.5f && outline->pos.y==10.5f);
        for(int c=0;c<3;c++){
            p.onMode(p.m_modeButtons->at(c));
            assert(!outline->isVisible() && cursor.isVisible());
            if(c==2)GameManager::sharedState()->glow=false;
            p.onSwatch(nullptr);
            assert(outline->isVisible() && !cursor.isVisible() && cfg.mode[c]);
            cursor.setVisible(true);
            p.syncIcons(0);
            assert(outline->isVisible() && !cursor.isVisible() && p.m_fields->hidden.size()==1);
            p.updateIconColors();
            assert(outline->isVisible() && !unrelated.isVisible());
            if(c==2){
                p.toggleGlow(nullptr);assert(!outline->isVisible() && cursor.isVisible());
                p.onSwatch(nullptr);assert(outline->isVisible() && !cursor.isVisible());
            }
            CCNode ordinary;ordinary.tag=99;p.onPlayerColor(&ordinary);
            assert(outline->isVisible() && !cursor.isVisible());
            ordinary.tag=21+c;p.onPlayerColor(&ordinary);
            assert(!outline->isVisible() && cursor.isVisible() && !unrelated.isVisible());
            p.onSwatch(nullptr);
            ordinary.tag=p.selected;p.onPlayerColor(&ordinary);
            assert(!outline->isVisible() && cursor.isVisible() && !cfg.mode[c]);
        }
        p.m_cursors=nullptr;
        p.onSwatch(nullptr);assert(outline->isVisible());
        cfg.on=false;p.syncIcons(0);assert(!outline->isVisible());
        cfg.on=true;p.syncIcons(0);assert(outline->isVisible());
    }
    ChollimaPalette noCursor;noCursor.m_cursors=nullptr;assert(noCursor.init());
    noCursor.onSwatch(nullptr);
    assert(noCursor.m_fields->outline->isVisible());
    assert(noCursor.m_fields->outline->getScaleX()*noCursor.m_fields->outline->getContentWidth()==24.f);
    std::cout<<"Android stock cursor,  missing or reset cursor, tab changes and Glow OK"<<std::endl;
#else
    for(int base:{0,1}){
        ChollimaPalette p;p.m_colorMode=base;
        for(int i=0;i<3;i++){auto n=new CCNode;n->setTag(i+base);p.m_modeButtons->push_back(n);}
        p.m_playerObjects=new CCArray; for(int j=0;j<8;j++)p.m_playerObjects->push_back(new ChollimaPreview);
        CCNode cursor;cursor.parent=p.m_mainLayer;cursor.setPosition({338.5f,34});
        p.m_cursors->push_back(&cursor);
        cfg.mode[0]=0;cfg.mode[1]=2;cfg.mode[2]=0;
        assert(p.init()); assert(static_cast<ChollimaPreview*>(p.m_playerObjects->at(2))->ball);
        auto& b=p.m_buttonMenu->children;
        assert(b.size()==2);
        auto n=b.front();
        auto gear=b.back();
        assert(gear->pos.y==n->pos.y && gear->pos.x+gear->size.width/2<n->pos.x-12.5f);
        assert(n->pos.x==314.5f && n->pos.y==34 && n->size.width==21);
        assert(n->pos.x+10.5f<338.5f-12.5f);
        for(int i=0;i<3;i++){
            if(i==2)GameManager::sharedState()->glow=false;
            p.onMode(p.m_modeButtons->at(i));
            p.onSwatch(n);
            assert(opened==-1 && cfg.mode[i] && cursor.pos.x==n->pos.x);
            for(int tick=0;tick<100;tick++)p.syncIcons(.1f);
            p.onSwatch(n);
            assert(opened==-1);
            p.onEditor(gear);
            assert(opened==i && cursor.pos.x==n->pos.x);
            opened=-1;
            p.onSwatch(n);
            assert(opened==-1);
            if(i==2)GameManager::sharedState()->glow=false;
            p.onMode(p.m_modeButtons->at(i));
            p.onSwatch(n);
            assert(opened==-1);
            auto gm=GameManager::sharedState();
            int effect=cfg.mode[i];
            gm->glow=false;p.syncIcons(0);
            assert(cursor.pos.x==(i==2?float(p.selected):n->pos.x));
            assert(cfg.mode[i]==effect);
            if(i==2){
                p.onSwatch(n);
                assert(opened==-1 && gm->glow && cursor.pos.x==n->pos.x);
                p.toggleGlow(p.m_glowToggler);
                assert(!gm->glow && cursor.pos.x==p.selected);
                p.onSwatch(n);
                assert(gm->glow && opened==-1);
            }
            gm->glow=true;p.syncIcons(0);
            assert(cursor.pos.x==n->pos.x && cfg.mode[i]==effect);
            CCNode ordinary;
            auto originalX=p.m_fields->moved.front().second.x;
            ordinary.tag=99;
            p.onPlayerColor(&ordinary);
            assert(cfg.mode[i] && cursor.pos.x==n->pos.x);
            ordinary.tag=p.selected;
            int last=i==1?1:2;
            int infos=p.infoCount;
            chooseEffect(i,last);
            p.onPlayerColor(&ordinary);
            assert(!cfg.mode[i] && cursor.pos.x==originalX && p.infoCount==infos);
            p.onPlayerColor(&ordinary);
            assert(p.infoCount==infos+1);
            p.onEditor(gear);
            assert(p.m_fields->preview.form==-2 && p.m_fields->preview.bound==i);
            assert(opened==i && !cfg.mode[i] && cursor.pos.x==originalX);
            opened=-1;
            p.onSwatch(n);
            assert(opened==-1 && cfg.mode[i]==last && cursor.pos.x==n->pos.x);
            int other=cfg.mode[(i+1)%3];
            ordinary.tag=24+i;p.onPlayerColor(&ordinary);
            if(i<2){
                for(auto obj:*p.m_playerObjects){
                    auto icon=static_cast<SimplePlayer*>(obj);
                    assert(icon->tint[i]==24+i);
                    icon->tint[i]=255;
                }
                p.syncIcons(.1f);
                for(auto obj:*p.m_playerObjects)assert(static_cast<SimplePlayer*>(obj)->tint[i]==24+i);
            }
            assert(pickedColor[i]==((24+i)<<16|10<<8|30));
            assert(!cfg.mode[i] && cursor.pos.x==24+i && cfg.mode[(i+1)%3]==other);
            p.onSwatch(n);assert(opened==-1 && cursor.pos.x==n->pos.x);
            cfg.on=false;p.syncIcons(0);assert(cursor.pos.x==24+i);
            cfg.on=true;p.syncIcons(0);assert(cursor.pos.x==n->pos.x);
        }
    }
#endif
    for(bool enabled:{false,true})for(int c=0;c<3;++c){
        cfg.on=enabled;
        chooseEffect(c,0);
        for(int mode:{4,1,5,6,2,8,7}){
            editEffect(c,mode);
            assert(cfg.on==enabled && !cfg.mode[c] && previewMode(c)==mode);
        }
        chooseEffect(c,previewMode(c));
        assert(cfg.on && cfg.mode[c]==7);
        cfg.on=false;
        editEffect(c,5);
        assert(!cfg.on && cfg.mode[c]==5 && previewMode(c)==5);
        cfg.paused[c]=true;
        chooseEffect(c,0);
        assert(cfg.paused[c] && previewMode(c)==5);
    }
    std::cout<<"Editing without enabling the layer or global switch OK"<<std::endl;
    ChollimaPalette alt; alt.m_buttonMenu=nullptr; assert(alt.init() && alt.m_mainLayer->children.at(0)->children.size()==2);
    auto art=badge::render(21,21,true);
    assert(!art[0].a && art[42*84].r==0 && art[42*84+42].g>200);
    std::ofstream("build/swatch.raw",std::ios::binary).write((char*)art.data(),art.size()*4);
    std::cout<<"Separate gear, swatch, white selection clearance, layer selection OK\n";
}


