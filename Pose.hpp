#pragma once
#include <algorithm>
#include <cmath>

// Normalize one animated pose as a whole. A circular effect remains circular
// even if the current pose is much wider than it is tall.
struct PoseBounds {
    float left=1e8f,right=-1e8f,bottom=1e8f,top=-1e8f;
    void include(float x,float y){
        left=std::min(left,x);right=std::max(right,x);
        bottom=std::min(bottom,y);top=std::max(top,y);
    }
    float extent() const {return std::max(right-left,top-bottom);}
    bool valid() const {return extent()>.001f && std::isfinite(extent());}
    template<class T> T normalize(T m)const{
        float s=1.f/extent();
        m.a*=s;m.b*=s;m.c*=s;m.d*=s;
        m.tx=(m.tx-(right+left)*.5f)*s;
        m.ty=(m.ty-(top+bottom)*.5f)*s;
        return m;
    }
};

// Retry during portal setup. Count rendered frames, not physics substeps.
struct PortalWatch {
    unsigned entered=0;
    bool pending=false;
    bool check(unsigned frame,bool changed,bool enabled){
        if(!enabled)return pending=false;
        if(changed){entered=frame;pending=true;}
        if(frame-entered>=8)pending=false;
        return pending;
    }
};
template<class Node,class Batch>
void restorePoseOnEntry(Node* pose,Batch* batch,bool enabled,bool dead,bool hidden,bool visible){
    if(!enabled || dead || hidden || !visible || !pose || !pose->getParent())return;
    for(auto parent=pose->getParent();parent;parent=parent->getParent()){
        if(parent==batch){
            if(!batch->isVisible())batch->setVisible(true);
            break;
        }
    }
    if(!pose->isVisible())pose->setVisible(true);
}
