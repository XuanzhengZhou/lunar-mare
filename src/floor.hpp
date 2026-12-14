#pragma once
#include "geo.hpp"
// Support of the gently sloping inner floor, widening at bends.
inline float floorFraction(float x,float z){
 if(z<-2890||z>1650||abs(x)>480)return 0;
 float r=abs(x-river(z)+11*field(x/126,z/164,989)+3.2f*field(x/42,z/51,847));
 float bend=(river(z+30)-river(z-30))/60;
 return smooth((z+2890)/580)*smooth((1650-z)/380)*smooth((107-r/sqrtf(1+.79f*bend*bend))/66);
}
inline void mantle(vector<float>& h,vector<float>& al){
 // Broad low points collect regolith. Keep superimposed impact bowls subtle.
 auto old=h;
 #pragma omp parallel for
 for(int z=-2890;z<1650;z++)for(int x=-480;x<=480;x++){
   float core=floorFraction(x,z);
   if(core<.001f)continue;
   int k=(z+CZ)*W+x+CX;
   float avg=0,weight=0;
   for(int a=-10;a<=10;a+=2)for(int b=-10;b<=10;b+=2){
     float w=1.f/(4.f+a*a+b*b);
     avg+=old[k+b*W+a]*w;weight+=w;
   }
   float q=field(x*.031f,z*.027f,1912);
   h[k]=lerp1(old[k],avg/weight,core*(.83f+.08f*q));
   al[k]=lerp1(al[k],.894f+.045f*q+.026f*field(x/85,z/65,125),.54f*core);
 }
}
