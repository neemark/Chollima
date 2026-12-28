#pragma once
namespace trailSource {
// Auto must not invent a tint when GD supplies no matching player color.
inline int automatic(bool first,bool second,int tie){
    if(!first && !second)return -1;
    if(first!=second)return first?0:1;
    return tie==0 || tie==1?tie:-1;
}
}
