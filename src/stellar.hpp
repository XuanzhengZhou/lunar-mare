struct Star {float x,y,z,mag,bv;};
static const Star catalog[]={
#include "stars.inc"
};
struct Speck {float y,inv,width,halo; RGB flux;};
static vector<vector<Speck>> projectStars(Frame c,int w,int h,int ss){
 vector<vector<Speck>> columns(w);
 float exposure=1-c.dawn;
 if(exposure<=0)return columns;
 float A=sinf(c.yaw),B=cosf(c.yaw),scale=max(.62f,h/(2160.f*ss))*ss;
 for(auto s:catalog){
   float d=s.x*A+s.z*B;
   if(d<.1f)continue;
   float x=w*.5f+h*c.f*(s.x*B-s.z*A)/d,y=h*(c.cy-c.f*s.y/d);
   if(x<-32||x>w+32||y<-32||y>h+32)continue;
   float e=E.x*s.x+E.y*s.y+E.z*s.z;
   if(e>.99986185f)continue;
   float power=exposure*min(.91f,.145f*expf(.47f*(5.9f-s.mag)))*(.44f+.56f*smooth((.99986f-e)*470));
   float warm=clamp(s.bv-.38f,-.7f,1.25f);
   float radius=(1.16f+.69f*power)*scale;
   int r=ceilf(radius*5);
   for(int i=max(0,int(x)-r);i<=min(w-1,int(x)+r);i++){
     float t=(i+.5f-x)/radius;
     float f=power*expf(-.5f*t*t),g=.065f*power*power*expf(-.08f*t*t);
     columns[i].push_back({y,1/radius,float(r),g/max(1.e-10f,f),{f*(1+.15f*warm),f,f*(1-.23f*warm)}});
   }
 }
 return columns;
}
