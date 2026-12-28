#include <Geode/modify/PlayLayer.hpp>

#include <Geode/loader/SettingV3.hpp>
#include <array>
#include <Geode/modify/CCSpriteBatchNode.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#ifdef _WIN32
#include <commdlg.h>
#else
#include <Geode/utils/async.hpp>
#endif
#include <Geode/utils/file.hpp>
#include <filesystem>
#include <fstream>
#include <Geode/loader/Dirs.hpp>
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/SimplePlayer.hpp>
#include <Geode/modify/CharacterColorPage.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include "SavedRamp.hpp"
#include "PhotoHeader.hpp"
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/binding/GJRobotSprite.hpp>
#include <Geode/binding/GJSpiderSprite.hpp>
#include <Geode/binding/CCPartAnimSprite.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <chrono>
#include <unordered_map>
#include "Pose.hpp"
#include <Geode/cocos/kazmath/include/kazmath/GL/matrix.h>
using namespace geode::prelude;
float advancePhase(int channel,int mode);

namespace {
constexpr int slotCount=6;
int activeSlot=0;
#include "EffectTabs.hpp"
#include "Presets.hpp"
#include "Metal.hpp"
#include "LayerPalette.hpp"
#include "GradientStrip.hpp"
#include "IconFilter.hpp"
struct Target {
    int index=-1,count=0;
    float stops[48]{};
};
std::string shineKey(int slot,int channel){
    return "shine-"+std::to_string(slot)+"-"+std::to_string(channel);
}
// Smooth abrupt velocity reversals once per new sample or loaded imprint.
using EchoTrace=std::array<float,32>;
EchoTrace smoothTrace(EchoTrace const& input){
    EchoTrace out{};
    auto at=[&](int i){return input[std::clamp(i,0,31)];};
    for(int i=0;i<32;++i)
        out[i]=(at(i-3)+6*at(i-2)+15*at(i-1)+20*at(i)+15*at(i+1)+6*at(i+2)+at(i+3))/64.f;
    return out;
}
struct Config {
    IconFilter excluded[8];
    bool waveTrail=true;float gain=1.f;
    int softness[3]{},bands[3]{},shine[3]{},trailChannel=-1;
    bool ghosts=false,trails=false,autoTrail=true;
    Target target[3];
    bool on=false, preview=false, forms[8]{}, steadyBall=true;
    int lastMode[3]{},mode[3]{},fadeAngle[3]{}; bool fade[3]{};
    LayerPalette palette[3];
    bool pinned[3]{};
    std::array<float,32> stamp[3]{};

    unsigned revision=0;
    int speed[3]{}, angle[3]{}, length[3]{};
    float sat=1; bool reverse=false,back[3]{},paused[3]{},rotate[3]{},hard[3]{};
} cfg;
struct Photo {
    float phase=0.f;
    Ref<CCTexture2D> texture;
    bool tried=false;
};
Photo photos[3];

int pickedColor[3]={-1,-1,-1};
auto photoPath(int channel){
    return Mod::get()->getConfigDir() / ((std::string(1,char('a'+activeSlot))+"-")+std::to_string(channel)+".png");
}

std::filesystem::path nativePath(std::string const& utf8){
#ifdef _WIN32
    return std::filesystem::u8path(utf8);
#else
    return std::filesystem::path(utf8);
#endif
}
bool readPhoto(std::filesystem::path const& path,Ref<CCTexture2D>& image,ByteVector* imported=nullptr){
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    auto size=in.tellg();
    if(size<8 || size>32*1024*1024)return false;
    ByteVector bytes(static_cast<size_t>(size));
    in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))return false;
    auto header=photoHeader::read(bytes);
    if(!header.valid())return false;
    CCImage decoded;
    auto format=bytes[0]==0xff?CCImage::kFmtJpg:CCImage::kFmtPng;
    if(!decoded.initWithImageData(bytes.data(),int(bytes.size()),format))return false;
    if(decoded.getWidth()!=header.width || decoded.getHeight()!=header.height)return false;
    auto tex=new CCTexture2D;
    bool ok=tex->initWithImage(&decoded);
    if(ok){image=tex;if(imported)*imported=std::move(bytes);}
    tex->release();
    return ok;
}
void reload(){
    auto m=Mod::get();
    cfg.on=m->getSettingValue<bool>("enabled");
    cfg.preview=m->getSettingValue<bool>("preview");
    cfg.steadyBall=m->getSettingValue<bool>("steady-ball");
    int i=0;
    for(auto key:{"primary","secondary","glow"}){
        auto v=m->getSettingValue<std::string>(key);
        cfg.mode[i++]=v=="Rainbow"?1:v=="HSV Wheel"?2:v=="Texture"?4:v=="Static Square"?5:v=="Static Circle"?6:v=="Echo"?7:v=="Metal"?8:0;
    }
    i=0;
    for(auto key:{"cube","ship","ball","ufo","wave","robot","spider","swing"})
    {
        cfg.excluded[i].set(m->getSettingValue<std::string>(std::string("skip-")+key));
        cfg.forms[i++]=m->getSettingValue<bool>(key);
    }
    for(int j=0;j<3;j++){
        cfg.fade[j]=m->getSavedValue<bool>("fade-"+std::to_string(j),false);
        cfg.fadeAngle[j]=m->getSavedValue<int>("fade-angle-"+std::to_string(j),0);
    }
    cfg.reverse=m->getSettingValue<bool>("reverse");
    for(int j=0;j<3;j++){
        auto suffix="-"+std::to_string(j);
        auto saved=m->getSavedValue<std::vector<int>>("stamp"+suffix);
        cfg.pinned[j]=saved.size()==32 && m->getSavedValue<bool>("pinned"+suffix,false);
        if(saved.size()==32)for(int k=0;k<32;k++)cfg.stamp[j][k]=std::clamp(saved[k],-1000,1000)*.001f;
        if(cfg.pinned[j])cfg.stamp[j]=smoothTrace(cfg.stamp[j]);
        cfg.back[j]=m->getSavedValue<bool>("reverse"+suffix,false);
        cfg.hard[j]=m->getSavedValue<bool>("hard"+suffix,false);
        cfg.rotate[j]=m->getSavedValue<bool>("photo-rotate"+suffix,false);
        cfg.paused[j]=m->getSavedValue<bool>("pause"+suffix,false);
        cfg.angle[j]=std::clamp(m->getSavedValue<int>("angle"+suffix,int(m->getSettingValue<int64_t>("angle"))),0,360);
        cfg.speed[j]=std::clamp(m->getSavedValue<int>("speed"+suffix,int(m->getSettingValue<int64_t>("speed"))),0,120);
        cfg.length[j]=std::clamp(m->getSavedValue<int>("length"+suffix,int(m->getSettingValue<int64_t>("scale"))),20,300);
    }
    cfg.ghosts=m->getSettingValue<bool>("ghost-color");
    cfg.waveTrail=m->getSettingValue<bool>("wave-trail");
    cfg.gain=m->getSettingValue<int64_t>("trail-brightness")*.01f;
    cfg.trails=m->getSettingValue<bool>("trail-color");
    auto source=m->getSettingValue<std::string>("trail-source");
    cfg.autoTrail=source=="Auto";
    cfg.trailChannel=source=="Col1"?0:source=="Col2"?1:source=="Glow"?2:
        cfg.mode[0]?0:cfg.mode[1]?1:cfg.mode[2]?2:-1;
    cfg.sat=m->getSettingValue<int64_t>("saturation")*.01f;

    ++cfg.revision;
    activeSlot=std::clamp(m->getSavedValue<int>("active-slot",m->getSavedValue<bool>("look-b",false)?1:0),0,slotCount-1);
    for(int c=0;c<3;c++){
        auto k=shineKey(activeSlot,c);
        cfg.softness[c]=cfg.hard[c]?0:std::clamp(m->getSavedValue<int>("blend-"+k,100),1,100);
        cfg.bands[c]=std::clamp(m->getSavedValue<int>("bands-"+k,100),25,300);
        cfg.shine[c]=std::clamp(m->getSavedValue<int>(shineKey(activeSlot,c),2),1,3);
        cfg.palette[c]=LayerPalette::read(activeSlot,c);
        auto key=std::string("last-")+char('a'+activeSlot)+"-"+std::to_string(c);
        cfg.lastMode[c]=effectTabs::migrate(std::clamp(m->getSavedValue<int>(key,2),1,8));
        auto& dst=cfg.target[c];
        dst=Target{};
        int index=m->getSavedValue<int>("morph-"+std::to_string(c),-1);
        if(index==savedRamp::id){
            savedRamp::load(m->getSavedValue<savedRamp::Data>(savedRamp::key(activeSlot,c)),dst);
            continue;
        }
        if(index<0 || index>=slotCount+9 || index==activeSlot)continue;
        bool preset=index>=slotCount;
        auto prefix=std::string("look-")+char('a'+index)+"-";
        if(!preset && !m->getSavedValue<bool>(prefix+"exists",false))continue;
        dst.index=index;
        auto source=preset?LayerPalette{}:LayerPalette::read(index,c);
        auto colors=palettes::get(preset?palettes::presetId(index-slotCount):0);
        dst.count=preset?colors.count:source.count;
        for(int i=0;i<dst.count;i++){
            int rgb=preset?colors.colors[i]:source.rgb[i];
            for(int j=0;j<3;j++)dst.stops[4*i+j]=((rgb>>(16-j*8))&255)/255.f;
            dst.stops[4*i+3]=preset?1.f:.01f*source.weight[i];
        }
    }
}
// Each player owns a time-based history. Samples run at 24 Hz, independent of FPS.
struct Motion {
    EchoTrace history{},filtered{};
    double previous=-1;
    float elapsed=0;

    bool sample(double time,float vertical){
        if(previous<0 || time<previous){previous=time;elapsed=0;return false;}
        elapsed+=float(std::min(time-previous,.2));
        previous=time;
        if(elapsed<1.f/24)return false;
        while(elapsed>=1.f/24){
            elapsed-=1.f/24;
            std::move(history.begin()+1,history.end(),history.begin());
            history.back()=std::tanh(vertical*.14f);

        }
        filtered=smoothTrace(history);
        return true;
    }
};
Motion motion[2];
std::array<float,32> lastTrace{};
bool haveTrace=false;
std::vector<int> encodedTrace(){
    std::vector<int> values;
    for(float sample:lastTrace)values.push_back(int(std::round(sample*1000)));
    return values;
}
void saveImprint(int channel){
    auto suffix="-"+std::to_string(channel);
    auto values=encodedTrace();
    // On a fresh install freeze the visible preview until gameplay is available.
    if(!haveTrace){
        float phase=advancePhase(channel,7);
        for(int i=0;i<32;++i)values[i]=int(std::round(720.f*std::sin(6.2831853f*(i*1.35f/31.f-phase))));
    }
    Mod::get()->setSavedValue("stamp"+suffix,values);
    Mod::get()->setSavedValue("pinned"+suffix,true);
}
const char* vs=R"glsl(
attribute vec4 a_position;
attribute vec2 a_texCoord;
attribute vec4 a_color;
uniform vec3 uAxisX;
uniform vec3 uAxisY;
uniform vec4 uParams;
uniform vec4 uOptions;
varying vec2 patternDir;

varying vec2 uv;
varying vec2 pos;
varying float opacity;
void main(){
 gl_Position=CC_MVPMatrix*a_position;
 uv=a_texCoord;
 vec3 local=vec3(a_position.xy,1.0);
 pos=vec2(dot(local,uAxisX),dot(local,uAxisY));
 float angle=uParams.y;
 if(abs(uParams.w)==4.0 && uOptions.z>0.5)angle+=uParams.x*6.2831853;
 patternDir=vec2(cos(angle),sin(angle));
 opacity=a_color.a;
}
)glsl";
const char* fs=R"glsl(
#ifdef GL_ES
precision highp float;
precision mediump int;
#endif
varying vec2 patternDir;
varying vec2 uv;
varying vec2 pos;
varying float opacity;
uniform vec4 uParams;
uniform vec4 uOptions;
uniform vec2 uFade;
uniform vec4 uHistory[8];
uniform vec2 uEcho;
float traceAt(int index){
 int block=index/4;
 return uHistory[block][index-4*block];
}
uniform sampler2D CC_Texture0;
#ifdef GL_ES
uniform highp sampler2D uImage;
#else
uniform sampler2D uImage;
#endif
uniform float uHard;
uniform float uFootprint;
uniform float uMorph;
vec3 sampleStrip(float h,float s,bool cycle){
 float f=cycle?fract(h):clamp(h,0.0,1.0);
 float x=f*(cycle?2048.0:2047.0);
 if(uHard>0.5)x=min(floor(f*2048.0),2047.0);
 // Hardware interpolation mixes adjacent stops and the two palette rows.
 vec3 rgb=texture2D(uImage,vec2((x+0.5)/2048.0,0.25+0.5*uMorph)).rgb;
 return mix(vec3(1.0),rgb,s);
}
vec3 spectrum(float h,float s,bool cycle){
 if(uFootprint<=0.0)return sampleStrip(h,s,cycle);
 // Integrate hard boundaries over one displayed pixel.
 float span=uFootprint;
#ifndef GL_ES
 // Evaluate the local slope before wrapping so seams do not inflate the filter.
 span=clamp(length(vec2(dFdx(h),dFdy(h))),0.00001,0.06);
#endif
 vec3 lo=sampleStrip(h-span*0.5,s,cycle);
 vec3 hi=sampleStrip(h+span*0.5,s,cycle);
 if(all(equal(lo,hi)))return lo;
 // Locate the discontinuity to within 1/64 of a screen pixel.
 float edge=0.0,stepSize=0.25;
 for(int k=0;k<6;k++){
   vec3 mid=sampleStrip(h+edge*span,s,cycle);
   edge+=all(equal(mid,lo))?stepSize:-stepSize;
   stepSize*=0.5;
 }
 return mix(hi,lo,0.5+edge);
}
void main(){
 bool wave=uOptions.w< -5.0;
 vec4 src=wave?vec4(1.0):texture2D(CC_Texture0,uv);
 float phase=uParams.x;
 float angle=uParams.y;
 float mode=abs(uParams.w);
 if(mode==4.0 && uOptions.z>0.5){
   phase=0.0;
 }
 if(uParams.w<0.0 && length(pos)>0.5)discard;
 // Native streaks use UV rather than world coordinates. Retain the
 // texture RGB and fade. Untintable trails bypass this program entirely.
 vec2 point=!wave && uOptions.w< -0.25 ? uv.yx-vec2(0.5) : pos;
 vec2 p=point*uParams.z;
 vec2 dir=patternDir;
 float h=phase;
 float sat=uOptions.x;
 if(mode<1.5) h+=dot(p,dir);
 else if(mode<2.5){
   float r=length(p);
   h+=(r>0.00001?atan(p.y,p.x):0.0)/6.2831853+angle/6.2831853;
   
 }
 vec3 col;
 if(mode>6.5){
   float axis=dot(p,dir)*uEcho.x+0.5;
   float along=mode>7.5?(uEcho.x>1.0?1.0-abs(mod(axis,2.0)-1.0):clamp(axis,0.0,1.0)):axis;
   float across=dot(point,vec2(-dir.y,dir.x));
   // Project one history across the rotated square. Length controls the
   // carrier wave, never the number of copies of a recorded jump.
   float span=abs(dir.x)+abs(dir.y);
   float historyU=clamp(0.5+dot(point,dir)*uEcho.x/span,0.0,1.0);
   float t=(mode>7.5?along:historyU)*31.0;
   int i=int(floor(t));
   float v=mix(traceAt(i),traceAt(i<31?i+1:31),fract(t));
   if(mode<7.5 && uEcho.y>0.5)v=sin(6.2831853*(along*1.35-phase))*.72;
   // Each cross-section spans one complete palette. Motion shifts the
   // starting hue without clipping the ends or stretching the middle.
   bool metallic=mode>7.5;
   float shift=metallic?v*uEcho.y:0.21*v;
   float band=0.5+across+shift+0.12*sin(6.2831853*(along-phase-(metallic?0.699:0.0)));
   col=spectrum(band,sat,true);
 }else if(mode>5.5){
   float r=length(p);
   float theta=(r>0.00001?atan(p.y,p.x):0.0)/6.2831853;
   col=spectrum(theta+angle/6.2831853,sat,true);
 }else if(mode>4.5){
   float y=dot(point,vec2(-sin(uFade.y),cos(uFade.y)));
   col=spectrum(dot(p,dir)+0.5,sat*mix(1.0,clamp(y+0.5,0.0,1.0),uFade.x),false);
 }else if(mode>3.5){
   vec2 coord=vec2(dot(p,dir),dot(p,vec2(dir.y,-dir.x)));
   coord*=uEcho;
   vec4 img=texture2D(uImage,fract(coord+vec2(phase+0.5,0.5)));
   col=mix(vec3(dot(img.rgb,vec3(0.299,0.587,0.114))),img.rgb,sat);
 }
 else col=spectrum(h,sat,true);

 if(uOptions.w>0.5 && abs(src.r-src.b)>0.015)col=vec3(1.0);
 if(uOptions.w<0.0)col=min(vec3(1.0),col*(-uOptions.w-(wave?10.0:0.0)));
 gl_FragColor=vec4(src.rgb*col*mix(1.0,opacity,uOptions.y),src.a*opacity);
}
)glsl";
struct Shader {
    CCGLProgram* p=nullptr;
    GLint morph,history,echo,axisX,axisY,params,options,sampler,fade,hard,footprint;
    struct Strip {
        Ref<CCTexture2D> texture;
        unsigned revision=0;
        int softness=-1;bool cycle=false,hard=false;
        int baseCount=0,targetCount=0;
        float colors[48]{},second[48]{};
        bool bind(int c,bool cyclic){
            if(!texture || revision!=cfg.revision || cycle!=cyclic){
                auto& base=cfg.palette[c];
                auto& target=cfg.target[c];
                // Mode changes, global settings and edits to other layers can
                // increment the revision without changing this strip.
                if(texture && cycle==cyclic && hard==cfg.hard[c] && softness==cfg.softness[c] &&
                   baseCount==base.count && targetCount==target.count &&
                   std::equal(colors,colors+4*baseCount,base.stops) &&
                   std::equal(second,second+4*targetCount,target.stops)){
                    revision=cfg.revision;
                    ccGLBindTexture2DN(1,texture->getName());
                    glActiveTexture(GL_TEXTURE0);
                    return true;
                }
                baseCount=base.count;targetCount=target.count;hard=cfg.hard[c];softness=cfg.softness[c];
                std::copy_n(base.stops,4*baseCount,colors);
                std::copy_n(target.stops,4*targetCount,second);
                gradientStrip::Pixels pixels;
                gradientStrip::build(pixels,base.stops,base.count,target.stops,target.count,cyclic,cfg.hard[c],softness);
                if(!texture){
                    auto t=new CCTexture2D;
                    constexpr int w=gradientStrip::width;
                    if(!t->initWithData(pixels.data(),kCCTexture2DPixelFormat_RGBA8888,w,2,{w,2})){
                        t->release();return false;
                    }
                    ccTexParams params{GL_LINEAR,GL_LINEAR,GL_REPEAT,GL_CLAMP_TO_EDGE};
                    t->setTexParameters(&params);
                    texture=t;t->release();
                }else{
                    ccGLBindTexture2DN(1,texture->getName());
                    glActiveTexture(GL_TEXTURE1);
                    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,gradientStrip::width,2,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
                    glActiveTexture(GL_TEXTURE0);
                }
                revision=cfg.revision;cycle=cyclic;
            }
            ccGLBindTexture2DN(1,texture->getName());
            glActiveTexture(GL_TEXTURE0);
            return true;
        }
    } strips[3];
    bool tried=false;
    bool setup(){
        if(tried)return p!=nullptr;
        tried=true;
        auto s=new CCGLProgram;
        if(!s->initWithVertexShaderByteArray(vs,fs)){s->release();log::error("Chollima shader compilation failed");return false;}
        s->addAttribute("a_position",kCCVertexAttrib_Position);
        s->addAttribute("a_texCoord",kCCVertexAttrib_TexCoords);
        s->addAttribute("a_color",kCCVertexAttrib_Color);
        if(!s->link()){s->release();log::error("Chollima shader link failed");return false;}
        s->updateUniforms();
        morph=s->getUniformLocationForName("uMorph");
        history=s->getUniformLocationForName("uHistory[0]");
        echo=s->getUniformLocationForName("uEcho");

        axisX=s->getUniformLocationForName("uAxisX");
        axisY=s->getUniformLocationForName("uAxisY");
        hard=s->getUniformLocationForName("uHard");
        footprint=s->getUniformLocationForName("uFootprint");
        params=s->getUniformLocationForName("uParams");fade=s->getUniformLocationForName("uFade");
        options=s->getUniformLocationForName("uOptions");
        sampler=s->getUniformLocationForName("uImage");
        p=s;log::info("Chollima shader ready");
        return true;
    }
} shader;
struct Track;
struct Layer {int channel,form;bool menu;int player;Track* track;};
using Map=std::unordered_map<CCSprite*,Layer>;
Map& layers(){static auto map=new Map;return *map;}
struct Track {
    inline static unsigned poseCount=0;
    Track()=default;
    Track(Track const&)=delete;
    Track& operator=(Track const&)=delete;
    std::vector<Ref<CCSprite>> held;
    CCNode* poseRoot=nullptr;
    CCNode* playerRoot=nullptr;
    PoseBounds bounds;
    unsigned poseFrame=~0u;
    bool toRoot(CCNode* s,CCAffineTransform& m)const{
        m={1,0,0,1,0,0};
        while(s && s!=poseRoot){
            if(!s->isVisible())return false;
            m=CCAffineTransformConcat(m,s->nodeToParentTransform());
            s=s->getParent();
        }
        return s && s==poseRoot;
    }
    void mapPart(CCSprite* sprite,CCAffineTransform& result){
        CCAffineTransform m;
        if(!poseRoot || !toRoot(sprite,m))return;
        auto frame=CCDirector::sharedDirector()->getTotalFrames();
        if(frame!=poseFrame){
            poseFrame=frame;bounds={};
            for(auto& ref:held){
                auto part=ref.data();
                CCAffineTransform transform;
                if(!toRoot(part,transform))continue;
                auto size=part->getContentSize();
                if(size.width<=0 || size.height<=0)continue;
                for(float x:{0.f,size.width})for(float y:{0.f,size.height}){
                    auto p=CCPointApplyAffineTransform(CCPoint(x,y),transform);
                    bounds.include(p.x,p.y);
                }
            }
        }
        if(bounds.valid())result=bounds.normalize(m);
    }
    int form=-1,player=0,iconID=0;
    bool enabled()const{
        return form<0 || (form<8 && cfg.forms[form] && cfg.excluded[form].allows(iconID));
    }
    void clear(){
        for(auto& s:held){
            auto it=layers().find(s.data());
            if(it!=layers().end() && it->second.track==this)layers().erase(it);
        }
        if(poseRoot)--poseCount;
        held.clear();poseRoot=playerRoot=nullptr;poseFrame=~0u;
    }
    ~Track(){clear();}
    void add(CCSprite* s,int channel,bool menu){
        if(!s)return;
        held.emplace_back(s);
        layers()[s]={channel,form,menu,player,this};
    }
    void glow(CCNode* n,bool menu){
        if(!n)return;
        if(auto s=typeinfo_cast<CCSprite*>(n))add(s,2,menu);
        if(!n->getChildrenCount())return;
        for(auto c:CCArrayExt<CCNode*>(n->getChildren()))glow(c,menu);
    }
    void parts(GJRobotSprite* r,bool menu){
        if(!r)return;
        if(!poseRoot)++poseCount;
        poseRoot=r;
        if(r->m_paSprite && r->m_paSprite->m_spriteParts)
            for(auto part:CCArrayExt<CCObject*>(r->m_paSprite->m_spriteParts))
                add(typeinfo_cast<CCSprite*>(part),0,menu);
        if(r->m_secondArray)
            for(auto part:CCArrayExt<CCObject*>(r->m_secondArray))
                add(typeinfo_cast<CCSprite*>(part),1,menu);
        glow(r->m_glowSprite,menu);
    }
};
}
// One-way ID migration. Never overwrite an existing Chollima setup.
static void importPreviousID(Mod* m){
    namespace fs=std::filesystem;
    auto save=nativePath(m->getSaveDir().string());
    auto config=nativePath(m->getConfigDir().string());
    std::error_code ec;
    // Pick one profile so old photos and presets cannot be mixed.
    auto prev=save.parent_path()/"vxmdq.chromium";
    auto legacy=(fs::exists(prev/"saved.json",ec) || fs::exists(prev/"settings.json",ec))
        ?"vxmdq.chromium":"vxmdq.chroma";
    auto copy=[&](fs::path const& dir,std::string const& file){
        auto src=dir.parent_path()/legacy/file;
        if(!fs::is_regular_file(src,ec))return false;
        fs::create_directories(dir,ec);
        auto copied=fs::copy_file(src,dir/file,fs::copy_options::skip_existing,ec);
        if(ec)log::warn("Could not import {}",file);
        return copied;
    };
    if(fs::exists(save/"saved.json",ec) || fs::exists(save/"settings.json",ec))return;
    bool settings=copy(save,"settings.json");
    bool saved=copy(save,"saved.json");
    copy(config,"layer.png");
    for(int i=0;i<slotCount;i++)for(int c=0;c<3;c++)
        copy(config,std::string(1,char('a'+i))+"-"+std::to_string(c)+".png");
    if((settings || saved) && !m->loadData())log::warn("Could not reload imported settings");
}
$execute {
    auto m=Mod::get();
    importPreviousID(m);
    for(auto key:{"primary","secondary","glow"})
        if(m->getSettingValue<std::string>(key)=="RGB Cycle")
            m->setSettingValue<std::string>(key,std::string("Rainbow"));
    reload();
    auto previous=m->getSavedValue<std::vector<int>>("echo-last-run");
    if(previous.size()==32){
        for(int i=0;i<32;++i)lastTrace[i]=.001f*std::clamp(previous[i],-1000,1000);
        haveTrace=true;
    }
    listenForAllSettingChanges([](auto,auto){reload();});
}
class $modify(ChollimaAttempt,PlayLayer){
    void onQuit(){
        if(haveTrace)Mod::get()->setSavedValue("echo-last-run",encodedTrace());
        PlayLayer::onQuit();
    }
    void resetLevel(){
        motion[0]={};motion[1]={};
        PlayLayer::resetLevel();
    }
};
int playerForm(PlayerObject* p){
    return p->m_isShip?1:p->m_isBall?2:p->m_isBird?3:p->m_isDart?4:p->m_isRobot?5:p->m_isSpider?6:p->m_isSwing?7:0;
}
class $modify(ChollimaPlayer, PlayerObject){
    struct Fields {Track t;unsigned ticks=0;PortalWatch portal;int ids[8]{};};
    void updatePlayerFrame(int id){PlayerObject::updatePlayerFrame(id);m_fields->ids[0]=id;}
    void updatePlayerShipFrame(int id){PlayerObject::updatePlayerShipFrame(id);m_fields->ids[1]=id;}
    void updatePlayerRollFrame(int id){PlayerObject::updatePlayerRollFrame(id);m_fields->ids[2]=id;}
    void updatePlayerBirdFrame(int id){PlayerObject::updatePlayerBirdFrame(id);m_fields->ids[3]=id;}
    void updatePlayerDartFrame(int id){PlayerObject::updatePlayerDartFrame(id);m_fields->ids[4]=id;}
    void createRobot(int id){PlayerObject::createRobot(id);m_fields->ids[5]=id;}
    void createSpider(int id){PlayerObject::createSpider(id);m_fields->ids[6]=id;}
    void updatePlayerSwingFrame(int id){PlayerObject::updatePlayerSwingFrame(id);m_fields->ids[7]=id;}
    void updatePlayerJetpackFrame(int id){PlayerObject::updatePlayerJetpackFrame(id);m_fields->ids[1]=id;}
    void update(float dt){
        PlayerObject::update(dt);
        auto& t=m_fields->t;
        auto play=PlayLayer::get();
        if(!cfg.on || !play || (this!=play->m_player1 && this!=play->m_player2)){
            m_fields->portal.pending=false;
            if(!t.held.empty() || t.poseRoot)t.clear();
            return;
        }
        t.player=this==play->m_player2?1:0;
        if(!m_isDead){
            auto& history=motion[t.player];
            if(history.sample(play->m_gameState.m_levelTime,float(m_yVelocity)) && !t.player){
                if(!haveTrace)log::info("Echo received gameplay samples");
                lastTrace=history.history;
                haveTrace=true;
            }
        }
        int f=playerForm(this);
        t.iconID=m_fields->ids[f];
        CCNode* pose=f==5?static_cast<CCNode*>(m_robotSprite):f==6?static_cast<CCNode*>(m_spiderSprite):nullptr;
        if(!cfg.forms[f] || !cfg.excluded[f].allows(t.iconID) ||
           (!cfg.mode[0] && !cfg.mode[1] && !cfg.mode[2])){
            m_fields->portal.pending=false;
            if(!t.held.empty() || t.poseRoot)t.clear();
            return;
        }
        if(!pose || m_isDead)m_fields->portal.pending=false;
        else if(m_fields->portal.check(CCDirector::sharedDirector()->getTotalFrames(),t.form!=f || t.poseRoot!=pose,true)){
            auto batch=f==5?m_robotBatchNode:m_spiderBatchNode;
            restorePoseOnEntry(pose,batch,true,m_isDead,m_isHidden,isVisible());
        }
        if(t.form==f && t.poseRoot==pose && !t.held.empty() && (!pose || (m_fields->ticks++%15)!=0))return;
        t.clear();t.form=f;t.playerRoot=this;
        t.add(m_iconSprite,0,false);t.add(m_iconSpriteSecondary,1,false);t.add(m_iconGlow,2,false);
        t.add(m_vehicleSprite,0,false);t.add(m_vehicleSpriteSecondary,1,false);t.add(m_vehicleGlow,2,false);
        if(f==5)t.parts(m_robotSprite,false);
        if(f==6)t.parts(m_spiderSprite,false);
    }
};
class $modify(ChollimaPreview, SimplePlayer){
    struct Fields {Track t;IconType type=IconType::Cube;};
    void updatePlayerFrame(int id,IconType type){
        SimplePlayer::updatePlayerFrame(id,type);
        m_fields->type=type;
        m_fields->t.iconID=id;
        if(!m_fields->t.held.empty())bindLayers(type);
    }
    void bindMenuIcon(){
        auto type=m_fields->type;
        if(m_robotSprite && m_robotSprite->isVisible())type=IconType::Robot;
        else if(m_spiderSprite && m_spiderSprite->isVisible())type=IconType::Spider;
        bindLayers(type);
    }
    void bindLayers(IconType type){
        auto& t=m_fields->t;
        int form=type==IconType::Jetpack?1:static_cast<int>(type);
        if(t.form==form && form!=5 && form!=6 && t.held.size()==3 &&
           t.held[0].data()==m_firstLayer && t.held[1].data()==m_secondLayer &&
           t.held[2].data()==m_outlineSprite)return;
        t.clear();
        t.form=form;
        if(t.form<0 || t.form>=8)return;
        t.add(m_firstLayer,0,true);t.add(m_secondLayer,1,true);t.add(m_outlineSprite,2,true);
        if(t.form==5)t.parts(m_robotSprite,true);
        if(t.form==6)t.parts(m_spiderSprite,true);
    }
};
// More Icons can rebuild the preview parts after updatePlayerFrame returns.
class $modify(ChollimaProfile, ProfilePage){
    bool init(int accountID, bool ownProfile){
        if(!ProfilePage::init(accountID,ownProfile))return false;
        // The icon row may appear before the network response or be rebuilt later.
        if(m_ownProfile){
            syncIcons(0.f);
            schedule(schedule_selector(ChollimaProfile::syncIcons),.1f);
        }
        return true;
    }
    void syncIcons(float){
        if(m_ownProfile && m_mainLayer)bindIcons(m_mainLayer);
    }
    void bindIcons(CCNode* node){
        if(node==m_list || !node->isVisible() || typeinfo_cast<FLAlertLayer*>(node))return;
        if(auto player=typeinfo_cast<SimplePlayer*>(node)){
            static_cast<ChollimaPreview*>(player)->bindMenuIcon();
            return;
        }
        if(node->getChildrenCount())
            for(auto child:CCArrayExt<CCNode*>(node->getChildren()))bindIcons(child);
    }
};
#include "Panel.hpp"
#include "PaletteBar.hpp"
#ifdef _WIN32
#include "QuickSwitch.hpp"
#endif
class $modify(ChollimaGarage, GJGarageLayer){
    bool init(){
        if(!GJGarageLayer::init())return false;
        bindPreview();
        schedule(schedule_selector(ChollimaGarage::syncPreview),0.1f);

        return true;
    }
    void syncPreview(float){bindPreview();}
    void bindPreview(){
        if(!m_playerObject)return;
        auto p=static_cast<ChollimaPreview*>(m_playerObject);
        if(p->m_robotSprite && p->m_robotSprite->isVisible())p->bindLayers(IconType::Robot);
        else if(p->m_spiderSprite && p->m_spiderSprite->isVisible())p->bindLayers(IconType::Spider);
        else p->bindLayers(m_iconType);
    }
};
#include "MorphClock.hpp"
MorphClock morphClock[3];
float advancePhase(int channel,int mode){
        using Clock=std::chrono::steady_clock;
        static Clock::time_point last[3]{Clock::now(),Clock::now(),Clock::now()};
        static float colorPhase[3]{};
        auto& phase=mode==4?photos[channel].phase:mode==8?metal::phase[channel]:colorPhase[channel];
        // All pieces of a pose, both players and every preview share one
        // phase sample per channel per displayed frame.
        static unsigned sampled[3]={~0u,~0u,~0u};
        auto frame=CCDirector::sharedDirector()->getTotalFrames();
        if(sampled[channel]==frame)return phase;
        sampled[channel]=frame;
        auto now=Clock::now();
        auto elapsed=std::chrono::duration<float>(now-last[channel]).count();
        last[channel]=now;
        float step=cfg.paused[channel]?0.f:std::min(elapsed,.25f)*cfg.speed[channel]/60.f;
        phase=std::fmod(phase+step*(cfg.reverse!=cfg.back[channel]?-1.f:1.f),1.f);
        morphClock[channel].update(activeSlot,cfg.target[channel].index,step);
        return phase;
}
bool applyShader(CCSprite* sprite,Layer layer,CCAffineTransform const* batch=nullptr){
        // The editor sample remains available while native glow is off.
        if(layer.channel==2 && layer.form>=0 && !GameManager::sharedState()->getPlayerGlow())return false;
        int mode=layer.form<0?previewMode(layer.channel):cfg.mode[layer.channel];
        bool streak=!sprite;
        if(!mode || (layer.menu && !cfg.preview) || (!streak && ((!batch && sprite->getBatchNode()) || !sprite->getTexture())))return false;
        auto sz=streak?CCSize{1,1}:sprite->getContentSize();
        if((!batch && (sz.width<=0 || sz.height<=0)) || !shader.setup())return false;
        auto& photo=photos[layer.channel];
        auto& image=photo.texture;
        if(mode==4){
            if(!photo.tried){
                photo.tried=true;
                auto path=photoPath(layer.channel);
                if(!path.exists() && activeSlot==0)path=Mod::get()->getConfigDir()/"layer.png";
                if(path.exists())readPhoto(nativePath(path.string()),image);
            }
            if(!image)return false;
            ccGLBindTexture2DN(1,image->getName());
            glActiveTexture(GL_TEXTURE0);
        }
        float phaseValue=advancePhase(layer.channel,mode);
        auto& target=cfg.target[layer.channel];
        bool morph=target.count && effectTabs::gradient(mode);
        float amount=morph?morphClock[layer.channel].amount:0.f;
        if(cfg.steadyBall && layer.form==2 && mode==2)phaseValue=0.f;
        auto p=shader.p;
        p->use();
        int c=layer.channel;
        if(mode!=4 && !shader.strips[c].bind(c,mode!=5))return false;
        p->setUniformLocationWith1f(shader.morph,amount);
        if(mode==4){
            float ratio=image->getPixelsWide()/float(image->getPixelsHigh());
            p->setUniformLocationWith2f(shader.echo,std::min(1.f,1.f/ratio),std::min(1.f,ratio));
        }
        if(mode==8){
            int shine=cfg.shine[c];
            static auto referenceTrace=metal::trace;
            p->setUniformLocationWith4fv(shader.history,referenceTrace.data(),8);
            p->setUniformLocationWith2f(shader.echo,cfg.bands[c]*.01f,shine==1?.65f:shine==2?1.f:1.35f);
        }
        if(mode==7){
            bool preview=layer.menu || layer.form<0 || cfg.paused[c];
            auto& trace=cfg.pinned[c]?cfg.stamp[c]:motion[layer.player].filtered;
            p->setUniformLocationWith4fv(shader.history,trace.data(),8);
            p->setUniformLocationWith2f(shader.echo,cfg.reverse!=cfg.back[c]?-1.f:1.f,preview && !cfg.pinned[c]?1.f:0.f);
        }
        auto space=batch?*batch:CCAffineTransform{1.f/sz.width,0,0,1.f/sz.height,-.5f,-.5f};
        if(!batch && layer.track && (layer.form==5 || layer.form==6))layer.track->mapPart(sprite,space);
        p->setUniformLocationWith3f(shader.axisX,space.a,space.c,space.tx);
        p->setUniformLocationWith3f(shader.axisY,space.b,space.d,space.ty);
        p->setUniformLocationWith4f(shader.params,phaseValue,cfg.angle[c]*.017453293f,100.f/cfg.length[c],float(layer.form==-1 && (mode==2 || mode==6)?-mode:mode));
        float filter=0;
        if(!streak && cfg.hard[c] && (layer.form<0 || cfg.paused[c])){
            auto director=CCDirector::sharedDirector();
            float screenScale=director->getWinSizeInPixels().width/director->getWinSize().width;
            float pixels=sz.width*std::abs(sprite->getScaleX())*screenScale;
            filter=1.f/std::max(32.f,pixels);
        }
        p->setUniformLocationWith1f(shader.footprint,filter);
        p->setUniformLocationWith1f(shader.hard,cfg.hard[c]?1.f:0.f);
        p->setUniformLocationWith2f(shader.fade,(cfg.fade[c] && !cfg.hard[c])?1.f:0.f,cfg.fadeAngle[layer.channel]*.017453293f);

        p->setUniformLocationWith4f(shader.options,cfg.sat,(!streak && sprite->isOpacityModifyRGB())?1.f:0.f,cfg.rotate[c]?1.f:0.f,streak?-(cfg.gain+(batch?10.f:0.f)):(c==0 && layer.track && (layer.form==5 || layer.form==6))?1.f:0.f);
        p->setUniformLocationWith1i(shader.sampler,1);
        return true;
}
class $modify(ChollimaDraw, CCSprite){
    void draw(){
        if(layers().empty())return CCSprite::draw();
        auto it=layers().find(this);
        if(it==layers().end())return CCSprite::draw();
        auto layer=it->second;
        if(!layer.track && !cfg.ghosts)return CCSprite::draw();
        if(layer.form>=0 && (!cfg.on || !cfg.mode[layer.channel] || (layer.track && !layer.track->enabled())))return CCSprite::draw();
        bool locked=false;
        if(layer.track && layer.form==2 && cfg.steadyBall && cfg.forms[2] && !layer.menu){
            // Counter the player's visual rotation only while this layer is drawn.
            // Never write back to PlayerObject physics or animation state.
            auto root=layer.track->playerRoot;
            CCAffineTransform t{1,0,0,1,0,0};
            for(CCNode* n=this;n;n=n->getParent()){
                t=CCAffineTransformConcat(t,n->nodeToParentTransform());
                if(n!=root)continue;
                float sign=t.a*t.d<t.b*t.c?-1.f:1.f;
                float angle=-std::atan2(t.b,t.a)*57.2957795f*sign;
                if(std::isfinite(angle) && std::abs(angle)>.001f){
                    auto center=getAnchorPointInPoints();
                    kmGLPushMatrix();
                    kmGLTranslatef(center.x,center.y,0);
                    kmGLRotatef(angle,0,0,1);
                    kmGLTranslatef(-center.x,-center.y,0);
                    locked=true;
                }
                break;
            }
        }
        if(applyShader(this,layer)){
            Ref<CCGLProgram> original=getShaderProgram();
            setShaderProgram(shader.p);
            CCSprite::draw();
            setShaderProgram(original.data());
        }else CCSprite::draw();
        if(locked)kmGLPopMatrix();
    }
};
#include <Geode/modify/CCMotionStreak.hpp>
#include <Geode/modify/GhostTrailEffect.hpp>
#include <Geode/modify/CCDrawNode.hpp>
#include "NativeTrails.hpp"
#include <Geode/modify/CCTextureAtlas.hpp>
#include "Batch.hpp"
