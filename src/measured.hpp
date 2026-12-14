#pragma once
#include "world.hpp"
// SLDEM2015 at 26 N. Local x follows increasing row and +z decreasing column.
// Distances in model cells of 2 m. One orientation for all shots.
namespace survey {
static float pixels[2400][1200];
inline void load(){
 FILE *f=fopen("mare.raw","rb");
 if(!f||fread(pixels,1,sizeof pixels,f)!=sizeof pixels){perror("mare.raw");exit(2);}
 fclose(f);
}
inline float surface(float x,float z) {
 float si=clamp(811.f-z/26.60f,0.f,1198.99f),sj=clamp(1200.f+x/29.61f,0.f,2398.99f);
 int i=int(si),j=int(sj);
 auto row=[&](int k){return lerp1(pixels[k][i],pixels[k][i+1],si-i);};
 float h=500*(lerp1(row(j),row(j+1),sj-j)+1.961f);
 float r2=x*x+z*z;
 return h-r2/(2*868700.f);
}
inline float mixAt(float x,float z){
 return max(smooth((abs(x)-850)/2050),smooth((z-2100)/1530));
}
}
