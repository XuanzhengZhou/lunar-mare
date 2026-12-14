#include "rim.hpp"
static unsigned short *shadow;
static double tangent0;
struct Optic{
 float cx=0,cy=0,power=0,pixel=1;
 float reflection=0,rad=0,aspect=1;
 void expose(Frame c,int w,int h){
   if(c.ortho>0||c.kind<42)return;
   double energy=0,sx=0,sy=0;
   // Integrate the part of the extended source visible through the notch.
   const double theta=c.az;
   for(auto r:ray){
     double lo=max(double(r.bottom),theta-r.top),hi=theta+r.top;
     if(hi<=lo)continue;
     double flux=(hi-lo)*sqrt(max(0.,1.-.55*(r.x*r.x+pow(.5*(hi+lo)-theta,2))/(ALPHA*ALPHA)));
     double z=cos(c.yaw)+sin(c.yaw)*r.x;
     sx+=flux*(w*.5+h*c.f*(cos(c.yaw)*r.x-sin(c.yaw))/z);
     sy+=flux*h*(c.cy-c.f*(hi+lo)*.5/z);
     energy+=flux;
   }
   if(energy<=0)return;
   cx=sx/energy;cy=sy/energy;
   float fraction=energy*2/(rays*ALPHA*3.14159265);
   float irradiance=sat(fraction*1.19f);
   float first=1.f-expf(-.16f*log1pf(irradiance*3.3e8f));
   power=.53f*first+.39f*sqrtf(irradiance);
   reflection=irradiance*(.55f+.45f*irradiance);
   pixel=h/1080.f;
   rad=1080*c.f*ALPHA/cos(c.yaw);
   aspect=sqrtf(sat(fraction*1.22f));
 }
 float filter(float xx,float yy,float mode)const{
    if(power==0)return 0;
    float x=(xx-cx)/pixel,y=(yy-cy)/pixel,r2=x*x+y*y;
    if(r2>320000)return 0;
    float r=sqrtf(r2),k=1.f;
    // Fit the optical response to the visible area of the extended source.
    float radius=rad*(.24f+.76f*aspect);
    float blur=2.25f+radius*(.61f+.12f*k);
    float response=6.1f*expf(-.5f*r2/(blur*blur))
      +1.15f/(1+r2/(blur*blur*4.3f))+.084f/(1+r2*.000107f);
    float v=0;
    for(int j=0;j<5;++j){
      float angle=.255f+.62831853f*j;
      float u=x*cosf(angle)+y*sinf(angle),d=x*sinf(angle)-y*cosf(angle);
      float w=.86f+.12f*radius+abs(u)*.014f;
      v+=expf(-fabsf(u)/94.f)*(.19f+.09f*cosf(j*2.42f))/(1+d*d/(w*w));
    }
    float iris=1.22f-.43f*aspect;
    float exposure=power*k*(response+iris*v)*(.34f+.66f*power);
    return (1-expf(-exposure))*smooth((560-r)/120);
 }
};
