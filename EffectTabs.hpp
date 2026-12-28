#pragma once
namespace effectTabs {
// Mode 3 was the retired solid fill. Keep every other saved ID stable.
constexpr int migrate(int m){return m==3?1:m;}
constexpr bool gradient(int m){return m==1 || m==2 || m==5 || m==6 || m==7 || m==8;}
constexpr bool circular(int m){return m==2 || m==6;}
constexpr bool animated(int m){return m==1 || m==2 || m==7 || m==8;}
constexpr int variant(bool circle,bool motion){return (motion?1:5)+(circle?1:0);}
constexpr int change(int id,int m,int remembered){
    if(id==9)return gradient(m)?m:(gradient(remembered)?remembered:1);
    if(id==4 || id==5)return variant(id==5,animated(m));
    if(id==10)return 7;
    if(id==56)return 8;
    if(id==8 && (m==7 || m==8))return m;
    if(id==8)return variant(circular(m),!animated(m));
    return id==7?4:id==3?0:m;
}
}
