#pragma once
#include "world.hpp"
inline float river(float z){return 205*sinf((z+380)/344)+62*sinf((z+180)/148);}
struct V{
 float x,y,z;
 V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
 V operator*(float a)const{return{x*a,y*a,z*a};}
 float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
 V unit()const{return *this*(1/sqrtf(dot(*this)));}
};
const V E=V{.2867882f,.409576f,.8660254f}.unit();
struct Plane{V n;float r;};
struct Block{
 V p;float r,tint;Plane face[60];int count;
 bool hit(V o,V d,float& near,V& normal) const{
    float far=1e9;near=-1e9;o=o-p;
    for(int i=0;i<count;i++){
      auto a=face[i]; float v=d.dot(a.n),t=a.r-o.dot(a.n);
      if(abs(v)<1e-7f){if(t<0)return false;continue;}
      t/=v;
      if(v<0){if(t>near){near=t;normal=a.n;}}else far=min(far,t);
      if(far<near)return false;
    }
    return near>0;
 }
};
