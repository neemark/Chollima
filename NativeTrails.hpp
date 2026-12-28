#pragma once
#include "TrailSource.hpp"

// A ghost owns the registration, so the lookup never retains a fading sprite.
class ChollimaGhostBinding final : public CCObject {
    CCSprite* sprite;
public:
    explicit ChollimaGhostBinding(CCSprite* s):sprite(s){}
    ~ChollimaGhostBinding() override{
        auto& map=layers();
        auto it=map.find(sprite);
        if(it!=map.end() && !it->second.track)map.erase(it);
    }
};
class $modify(ChollimaGhost,GhostTrailEffect){
    void trailSnapshot(float dt){
        auto play=PlayLayer::get();
        int c=cfg.trailChannel;
        if(!play || !cfg.on || !cfg.ghosts || c<0 || !cfg.mode[c])
            return GhostTrailEffect::trailSnapshot(dt);
        auto p=play->m_player1;
        if(!p || p->m_ghostTrail!=this)p=play->m_player2;
        if(!p || p->m_ghostTrail!=this)
            return GhostTrailEffect::trailSnapshot(dt);
        auto parent=m_objectLayer;
        auto before=parent?parent->getChildrenCount():0;
        auto localBefore=getChildrenCount();
        int form=playerForm(p),player=p==play->m_player2;
        GhostTrailEffect::trailSnapshot(dt);
        // Only look at nodes appended by this snapshot, not the level tree.
        auto bind=[&](CCNode* node,unsigned start){
            if(!node || node->getChildrenCount()<=start)return;
            auto children=node->getChildren();
            for(unsigned i=start;i<children->count();++i){
                auto s=typeinfo_cast<CCSprite*>(children->objectAtIndex(i));
                if(!s || s==m_iconSprite || s->getBatchNode() || layers().contains(s))continue;
                auto token=new ChollimaGhostBinding(s);
                s->setUserObject("vxmdq.chollima/ghost",token);
                token->release();
                layers()[s]={c,form,false,player,nullptr};
                static bool logged=false;
                if(!logged){log::debug("Chollima ghost bound");logged=true;}
            }
        };
        bind(parent,before);
        bind(this,localBefore);
    }
};

class $modify(ChollimaSpiderTrail,CCMotionStreak){
    void draw(){
        auto play=PlayLayer::get();
        if(!play || !cfg.on || !cfg.trails || cfg.trailChannel<0 || !getParent() || m_uNuPoints<2)return CCMotionStreak::draw();
        for(auto p:{play->m_player1,play->m_player2}){
            if(!p || p->m_regularTrail!=this || p->m_isDead ||
               p->m_isHidden || !p->isVisible() || !p->getParent())continue;
            int form=playerForm(p),c=cfg.trailChannel;
            auto render=[&]{
                if(p->m_disableStreakTint || !m_pTexture || !getShaderProgram())
                    return CCMotionStreak::draw();
                if(cfg.autoTrail){
                    if(!m_pColorPointer || m_uNuPoints>m_uMaxPoints)return CCMotionStreak::draw();
                    auto rgb=m_pColorPointer+8*(m_uNuPoints-1);
                    auto matches=[&](ccColor3B col){return rgb[0]==col.r && rgb[1]==col.g && rgb[2]==col.b;};
                    bool first=matches(p->m_playerColor1),second=matches(p->m_playerColor2);
                    c=trailSource::automatic(first,second,c);
                    if(c<0 || !cfg.mode[c])return CCMotionStreak::draw();
                }
                if(!applyShader(nullptr,{c,form,false,p==play->m_player2,nullptr}))
                    return CCMotionStreak::draw();
                Ref<CCGLProgram> original=getShaderProgram();
                setShaderProgram(shader.p);
                CCMotionStreak::draw();
                setShaderProgram(original.data());
                static bool logged=false;
                if(!logged){log::debug("Chollima regular trail drawn");logged=true;}
            };
            return render();
        }
        CCMotionStreak::draw();
    }
};

 // HardStreak submits untextured triangles. Keep its vertices and alpha intact.
class $modify(ChollimaWave,CCDrawNode){
    void draw(){
        if(!cfg.on || !cfg.waveTrail || cfg.trailChannel<0)return CCDrawNode::draw();
        auto play=PlayLayer::get();
        if(!play)return CCDrawNode::draw();
        for(auto p:{play->m_player1,play->m_player2}){
            if(!p || p->m_waveTrail!=static_cast<CCDrawNode*>(this) || !getShaderProgram())continue;
            int c=cfg.trailChannel;
            if(cfg.autoTrail){
                auto color=getColor();
                auto matches=[&](ccColor3B rgb){return color.r==rgb.r && color.g==rgb.g && color.b==rgb.b;};
                bool first=matches(p->m_playerColor1),second=matches(p->m_playerColor2);
                c=trailSource::automatic(first,second,p->m_switchWaveTrailColor?0:1);
                if(c<0)break;
            }
            if(!cfg.mode[c])break;
            auto tip=p->m_waveTrail->m_currentPoint;
            constexpr float scale=1.f/180.f;
            CCAffineTransform space{scale,0,0,scale,-tip.x*scale,-tip.y*scale};
            if(!applyShader(nullptr,{c,4,false,p==play->m_player2,nullptr},&space))break;
            Ref<CCGLProgram> original=getShaderProgram();
            setShaderProgram(shader.p);
            CCDrawNode::draw();
            setShaderProgram(original.data());
            return;
        }
        CCDrawNode::draw();
    }
};
