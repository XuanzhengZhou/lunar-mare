// First-order reflected ray bundles. Source offsets and pupil magnifications from paths.py.
// Each path maps a decentered entrance pupil to a defocused aperture image.
struct Bundle{
 float x,y,r,amount,soft; RGB tint;
};
struct Glass {
 Bundle g[5];
 int count=0;
 void prepare(const Optic& l,Frame f,int w,int h,float gain){
   if(l.power<=0 || gain<=0)return;
   float x=l.cx-w*.5f,y=l.cy-h*.5f,field2=(x*x+y*y)/(h*h*1.f);
   float energy=gain*l.reflection*smooth(field2/.032f);
   auto add=[&](float pupil,float mag,float strength,float blur,RGB tint){
     float z=mag*(1+.13f*field2);
     float r=h*sqrtf(powf(pupil*f.f/17.f,2)+powf(mag*ALPHA*f.f,2));
     g[count++]={w*.5f+x*z,h*.5f+y*z,r,strength*energy,blur,tint};
   };
   add(.915f,-.543f,.028f,.43f,{.76f,.94f,1});
   add(-.104f,-1.06f,.074f,.60f,{.60f,1,.94f});
   add(.486f,-1.52f,.035f,.22f,{.88f,.94f,1});
   add(-.444f,.524f,.023f,.42f,{1,.87f,.81f});
   add(-1.095f,-.266f,.013f,.60f,{.80f,.81f,1});
 }
 RGB sample(float x,float y)const{
   RGB c={0,0,0};
   for(int i=0;i<count;i++){
      const auto& b=g[i];
      if(fabs(x-b.x)>b.r*1.8f||fabs(y-b.y)>b.r*1.8f)continue;
      float u=(x-b.x)/b.r,v=(y-b.y)/b.r;
      float r=sqrtf(u*u+v*v);
      float a=remainderf(atan2f(v,u)-.255f, .62831853f);
      float rho=r*(.28f+.72f*cosf(a));
      float mask=smooth(.5f+(.93f-rho)/(2*b.soft));
      float roll=.67f+.35f*expf(-powf((rho-.85f)/b.soft,2.f));
      float light=b.amount*mask*roll;
      c.r+=light*b.tint.r;c.g+=light*b.tint.g;c.b+=light*b.tint.b;
   }
   return c;
 }
};
