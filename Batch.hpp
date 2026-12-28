#pragma once
// Leave animation, transforms, visibility and blend setup to the game.
// Only split a complete atlas draw while the owning batch is on the stack.
namespace chollimaBatch {
inline thread_local CCSpriteBatchNode* current=nullptr;
struct Scope {
    CCSpriteBatchNode* previous=current;
    explicit Scope(CCSpriteBatchNode* batch){current=batch;}
    ~Scope(){current=previous;}
};
}
class $modify(ChollimaBatch, CCSpriteBatchNode){
    void draw(){
        chollimaBatch::Scope scope(cfg.on && Track::poseCount ? this : nullptr);
        CCSpriteBatchNode::draw();
    }
};
class $modify(ChollimaAtlas, CCTextureAtlas){
    void drawNumberOfQuads(unsigned n,unsigned start){
        auto batch=chollimaBatch::current;
        if(!batch || start || !n || n>128 || batch->getTextureAtlas()!=this || n!=getTotalQuads())
            return CCTextureAtlas::drawNumberOfQuads(n,start);
        chollimaBatch::Scope guard(nullptr);
        auto list=batch->getDescendants();
        auto atlas=this;
        if(!list || !list->count() || list->count()>128 ||
           !atlas || atlas->getTotalQuads()!=list->count() || !batch->getShaderProgram())
            return CCTextureAtlas::drawNumberOfQuads(n,start);

        CCSprite* indexed[128]{};
        int channels[128];
        int form=0,player=0;
        bool menu=false;
        Track* owner=nullptr;
        bool active=false;
        for(auto s:CCArrayExt<CCSprite*>(list)){
            auto it=layers().find(s);
            if(it==layers().end())continue;
            auto& l=it->second;
            if((l.form!=5 && l.form!=6) || !l.track || !l.track->enabled() || (l.menu && !cfg.preview))continue;
            if((owner && l.track!=owner) || s->getAtlasIndex()>=list->count())
                return CCTextureAtlas::drawNumberOfQuads(n,start);
            owner=l.track;
            form=l.form;player=l.player;menu=l.menu;
            unsigned index=s->getAtlasIndex();
            if(indexed[index])return CCTextureAtlas::drawNumberOfQuads(n,start);
            indexed[index]=s;
            channels[index]=l.channel;
            active|=cfg.mode[l.channel]!=0;
        }
        if(!active || !shader.setup() || !batch->getChildrenCount())return CCTextureAtlas::drawNumberOfQuads(n,start);


        auto q=atlas->getQuads();
        PoseBounds bounds;
        if(!q)return CCTextureAtlas::drawNumberOfQuads(n,start);
        unsigned count=atlas->getTotalQuads();
        if(count!=list->count() || count>128)return CCTextureAtlas::drawNumberOfQuads(n,start);
        for(unsigned i=0;i<count;i++){
            if(!indexed[i])continue;
            auto& quad=q[i];
            if(quad.bl.vertices.x==quad.tr.vertices.x && quad.bl.vertices.y==quad.tr.vertices.y)continue;
            for(auto v:{quad.bl.vertices,quad.br.vertices,quad.tl.vertices,quad.tr.vertices})
                bounds.include(v.x,v.y);
        }
        if(!bounds.valid())return CCTextureAtlas::drawNumberOfQuads(n,start);
        auto space=bounds.normalize(CCAffineTransform{1,0,0,1,0,0});


        // Keep atlas order and draw adjacent quads of the same layer together.
        auto channelOf=[&](unsigned i){
            auto s=indexed[i];
            if(!s)return -1;
            int channel=channels[i];
            return cfg.mode[channel]?channel:-1;
        };
        unsigned first=0;
        if(!menu){
            // Preserve a full native player draw even if partial atlas draws
            // are unavailable. Avoid double blending during player fades.
            CCTextureAtlas::drawNumberOfQuads(n,start);
            for(unsigned i=0;i<count;i++){
                auto const& v=q[i];
                if(!v.bl.colors.a && !v.br.colors.a && !v.tl.colors.a && !v.tr.colors.a)continue;
                if(v.bl.colors.a!=255 || v.br.colors.a!=255 || v.tl.colors.a!=255 || v.tr.colors.a!=255)return;
            }
            while(first<count && channelOf(first)<0)++first;
        }
        for(unsigned i=first;i<count;){
            int channel=channelOf(i);
            unsigned end=i+1;
            while(end<count && channelOf(end)==channel)++end;
            if(channel>=0 && applyShader(indexed[i],Layer{channel,form,menu,player,owner},&space)){
                shader.p->setUniformsForBuiltins();
            }else{
                batch->getShaderProgram()->use();
                batch->getShaderProgram()->setUniformsForBuiltins();
            }
            CCTextureAtlas::drawNumberOfQuads(end-i,i);
            i=end;
        }
        batch->getShaderProgram()->use();
    }
};
