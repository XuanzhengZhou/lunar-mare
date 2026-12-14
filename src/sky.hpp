inline float cloud(V p){
 float a=0,w=.61f;
 for(int i=0;i<7;i++){
   a+=w*field(p.x+.61f*p.z,p.y-.26f*p.z,850+i);
   p={1.53f*p.x-1.38f*p.y,1.38f*p.x+1.53f*p.y,p.z*2.06f};w*=.64f;
 }
 return a;
}
inline RGB sky(float dx,float dy,float dz,const Frame& c){
 V v=V{dx,dy,dz}.unit();
 RGB black{.002f,.002f,.0028f};
 if(v.dot(E)<.99975f)return black;
 V p=(v*v.dot(E)-E)*(1/.01662f);
 float r=sqrtf(p.dot(p));
 float edge=expf(-abs(1-r)*115);
 float angle=c.az;
 V sun=V{0,angle,1}.unit();
 float arc=smooth((p.dot(sun)+.04f)*2.1f);
 float air=arc*(edge+.15f*expf(-abs(1-r)*23));
 if(r>1)return {.002f+.16f*air,.002f+.47f*air,.003f+.9f*air};
 V normal=(p-v*sqrtf(max(0.f,1-r*r))).unit();
 float day=sat(normal.dot(sun));
 if(day<=0)return black;
 V g=normal;
 float rot=.11f+.000036f*c.time;
 g={normal.x*cosf(rot)-normal.z*sinf(rot),normal.y,normal.x*sinf(rot)+normal.z*cosf(rot)};
 float coast=cloud(g*3.4f);
 float land=smooth((coast-.22f)*13);
 float curl=cloud(g*5.f);
 V wind={g.x+.18f*curl,g.y+.06f*curl,g.z};
 float cover=smooth((cloud(wind*13)+.19f*cloud(g*47)+.18f)*1.85f);
 float light=powf(day,.42f)*(1.f+.6f*smooth((3.f-c.f)/2));
 float water=.08f+.07f*land;
 return {light*(water+.97f*cover)+.26f*air,light*(.32f+.085f*land+.79f*cover)+.51f*air,
         light*(.69f-.32f*land+(.56f+.29f*land)*cover)+.83f*air};
}
static vector<Block> blocks;
struct Sample{float d;RGB color;};
#include "basalt.hpp"
inline void rubble(vector<Sample>& line,float dx,float dz,Frame c,float nf,float shift){
 fill(line.begin(),line.end(),Sample{1e9f,{}});
 V o={c.x,c.y,c.z}; float A=sinf(c.yaw),B=cosf(c.yaw);
 for(auto& b:blocks){
   if((c.time<1266||c.time>=18546)&&hero(b))continue;
   V r=b.p-o;float d=r.x*A+r.z*B;
   if(d<.1f||abs(dx*r.z-dz*r.x)>b.r*1.65f*sqrtf(dx*dx+dz*dz))continue;
   float y=shift-nf*r.y/d,span=nf*b.r*1.44f*(1+abs(r.y)/d)/max(.1f,d-b.r*1.4f);
   int lo=clamp(y-span,0.f,float(line.size())),hi=clamp(y+span+1,0.f,float(line.size()));
   for(int i=lo;i<hi;i++){
     V v{dx,(shift-i-.5f)/nf,dz},n;float t;
     if(!b.hit(o,v,t,n)||t>=line[i].d)continue;
     V p=o+v*t;
     float u=p.x-.57f*p.z,w=p.y+.68f*p.z;
     float a=field(u*.39f,w*.42f,785),f=field(u*1.52f,w*1.5f,871);
     float grain=field(u*4.1f,w*4.1f,427);
     float chip=smooth(1-abs(a+.18f*f)*10);
     n=(n+V{.19f*f,.21f*a,.13f*grain}).unit();
     auto clear=[&](V sun){
       if(p.z<-3360&&p.z>-3510&&abs(p.x+70)<75){
         for(int k=2;k<6;k++){
            auto &big=blocks[k];V normal;float depth;
            if(&b!=&big&&big.hit(p,sun,depth,normal))return false;
         }
       }
       for(float j=1;j<1800;j+=max(1.f,j*.039f)){
        V h=p+sun*j;
        if(h.z+CZ>=H-1)break;
        if(height(h.x+CX,int(h.z+CZ))>h.y+.24f)return false;
       }
       return true;
     };
     float night=.107f+.41f*sqrtf(sat(n.dot(E)))*(clear(E)?1.f:0.f);
     V s=V{0,c.az,1}.unit();
     float day=c.dawn&&n.dot(s)>0&&clear(s)?sqrtf(sat(n.dot(s)))*1.27f:0;
     float value=night*(1-.78f*c.dawn)+day*(.55f+.45f*c.dawn);
     int row=floorf(p.z+CZ);
     float soil=lerp1(height(p.x+CX,row),height(p.x+CX,row+1),p.z+CZ-row);
     float grit=volume((p-b.p)*9.1f,84)*smooth(1.8f-11*t/nf)+.62f*volume((p-b.p)*23.1f,908)*smooth(1.7f-25*t/nf);
     float color=value*b.tint*(.96f+.31f*a+.23f*f+.22f*grain-.33f*chip+.22f*grit)*(.31f+.69f*smooth((p.y-soil)/min(1.42f,.55f*b.r)));
     line[i]={t,rgb(color*(1-c.dawn),color*c.dawn,c.dawn)};
   }
 }
}
