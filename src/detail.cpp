#include "fine.hpp"
#include "floor.hpp"
#include "channel.hpp"
#include <sys/mman.h>
#include <fcntl.h>
int main(){
 int fd=open("build/mare.bin",O_RDONLY);if(fd<0)return 2;
 auto m=(Surface*)mmap(nullptr,sizeof(Surface)*N,PROT_READ,MAP_SHARED,fd,0);
 if(m==MAP_FAILED)return 3;
 FILE* file=fopen("build/fine.bin","wb");if(!file)return 4;
 // Each metre-scale patch has a characteristic clast density and a soil response.
 struct Patch {float floor,source,rough;};
 constexpr int cw=2*LX, ch=EX-FZ;
 vector<Patch> map(cw*ch);
 #pragma omp parallel for
 for(int j=0;j<ch;j++)for(int i=0;i<cw;i++){
   float x=i-LX,z=j+FZ;
   auto cut=channel(x,z);
   float core=floorFraction(x,z);
   float apron=smooth((63-hypotf(x+70,(z+3390)*1.25f))/36);
   int k=(CZ+FZ+j)*W+CX-LX+i;
   float ejecta=smooth(((m[k].key&65535)/24000.f-.98f)*6);
   float patch=smooth(.49f+.71f*field(x*.042f,z*.043f,127)+.31f*field(x*.17f,z*.16f,6));
   float source=(.26f+.74f*patch)*sat(.7f*cut.talus+cut.ledge+apron+.73f*ejecta)*(1-core);
   map[j*cw+i]={core,source,(.58f+.26f*patch+.44f*source)*(1-.405f*core)};
 }
 long long counts[4][4]={};
 constexpr int band=384;
 vector<Packed> packed(size_t(FU)*band);
 vector<Fine> a(FU*(band+72));
 for(int start=0;start<FV;start+=band){
 int lo=max(start-1,0),end=min(start+band,FV),hi=min(end+64,FV);
 #pragma omp parallel for
 for(int j=lo;j<hi;j++)for(int i=0;i<FU;i++){
   float x=i/float(F)-LX,z=j/float(F)+FZ;
   float u=i%F/float(F),v=j%F/float(F);
   int k=(CZ+FZ+j/F)*W+CX-LX+i/F;
   auto row=[&](int l){return lerp1(m[l].y,m[l+1].y,u);};
   float h=lerp1(row(k),row(k+W),v);
   float f=field(x*.84f,z*.84f,31),g=field(x*2.02f,z*2.02f,983),b=field(x*4.7f,z*4.7f,711);
   int r=min(j/F,ch-2)*cw+min(i/F,cw-2);
   auto rr=[&](int l){return lerp1(map[l].rough,map[l+1].rough,u);};
   float rough=lerp1(rr(r),rr(r+cw),v);
   a[(j-lo)*FU+i]={h+edgeWeight(x,z)*(.031f*f+.015f*g+.0075f*b+.0041f*field(x*9.7f,z*9.7f,871))*rough,1+rough*(.054f*g+.051f*b),0,0};
 }
 // One candidate per 2 x 2 m patch. Replay bands deterministically across seams.
 for(int iz=max(0,lo/F-4);iz<min(ch,hi/F+5);iz++)for(int ix=0;ix<cw;ix++){
   int seed=551;auto U=[&](){return hash1(ix,iz,seed++);};
   int x=ix*F+int(F*U()),z=iz*F+int(F*U());
   auto patch=map[iz*cw+ix];
   bool pit=U()<.016f;
   float ejected=smooth(.46f+.77f*field(ix*.044f,iz*.053f,31)+.35f*field(ix*.13f,iz*.11f,678));
   float chance=lerp1(.085f,.025f,patch.floor)*(.34f+1.32f*ejected)+.45f*patch.source;
   if(!pit&&U()>chance)continue;
   float angle=6.283185f*U(),c=cosf(angle),s=sinf(angle);
   float r=pit?1.68f+powf(U(),6)*23.f:1.36f+min(19.f,1.37f*(powf(.005f+.995f*U(),-.47f)-1))*(.64f+.69f*patch.source);
   if(!pit&&patch.floor>.13f)r=min(r,10.3f);
   float cap=.126f+.33f*U(),ratio=.49f+.44f*U(),shade=.78f+.49f*U();
   float wt=edgeWeight(x/float(F)-LX,z/float(F)+FZ);
   if(z>=start&&z<end&&wt>.98f){
     int zone=patch.floor>.85f?0:(patch.source>.36f?2:1);
     float diam=r*4/F;
     counts[zone][pit?3:diam<.5f?0:diam<1.f?1:2]++;
   }
   int e=ceilf(1.43f*r);
   if(x<e||x+e>=FU)continue;
   float sx=.38f*(U()-.5f),sz=.31f*(U()-.5f);
   for(int j=max(lo-z,-e);j<=min(hi-z-1,e);j++)for(int i=-e;i<=e;i++){
     float u=(i*c+j*s)/r,v=(j*c-i*s)/r;
     Fine& b=a[(z+j-lo)*FU+x+i];
     if(pit){
       float q=sqrtf(u*u+v*v*(1.14f+.75f*sz))*(1+.06f*field(3*u,3*v,ix+iz));
       float worn=.26f+.66f*hash1(ix,iz,779);
       b.y+=wt*r/F*worn*(.021f*smooth(1-abs(q-1)*2.8f)-.134f*smooth(1-q*q))*(1-.35f*patch.floor);
     }else{
       float edge=min({.91f-abs(u)-.28f*abs(v),ratio-abs(v)-.18f*abs(u),.71f+.63f*u-.38f*v});
       if(edge<=0) continue;
       float f=min(1.29f*edge,cap+sx*u+sz*v+.035f*field((x+i)*.32f,(z+j)*.32f,401));
       if(f>0){b.y+=wt*r/F*f;b.cold*=lerp1(1,shade,smooth(edge*9));}
     }
   }
 }
 #pragma omp parallel for
 for(int j=max(1,start);j<min(end,FV-1);j++)for(int i=1;i<FU-1;i++){
    int k=(j-lo)*FU+i;
    int l=(CZ+FZ+j/F)*W+CX-LX+i/F;
    float u=i%F/float(F),v=j%F/float(F);
    float dx=F*.5f*(a[k+1].y-a[k-1].y)-(m[l+1].y-m[l-1].y)*.5f;
    float dz=F*.5f*(a[k+FU].y-a[k-FU].y)-(m[l+W].y-m[l-W].y)*.5f;
    float shadow=0,horizon=-10;
    for(int r:{1,3,6,12,24,45,64})if(j+r<FV&&i+r/3<FU){
      shadow=max(shadow,(a[k+r*FU+r/3].y-a[k].y)*F/r-.47f);
      horizon=max(horizon,(a[k+r*FU].y-a[k].y)*F/r);
    }
    auto row=[&](int t){return lerp1(m[t].cold,m[t+1].cold,u);};
    a[k].cold*=lerp1(row(l),row(l+W),v)*clamp(1-.34f*dx-1.08f*dz-.54f*shadow,.26f,1.78f);
    a[k].slope=dz;a[k].horizon=horizon;
 }
 size_t n=size_t(end-start)*FU;
 #pragma omp parallel for
 for(size_t k=0;k<n;k++){
   auto t=a[(start-lo)*FU+k];
   packed[k]={t.y,uint16_t(clamp(int(t.cold*48000+.5f),0,65535)),int8_t(clamp(lrintf(t.slope*94),-127L,127L)),int8_t(clamp(lrintf(t.horizon*108),-127L,127L))};
 }
 if(fwrite(packed.data(),sizeof(Packed),n,file)!=n)return 5;
 }
 for(int z=0;z<3;z++){
   long long cells=0;
   for(int j=0;j<ch;j++)for(int i=0;i<cw;i++){
     auto u=map[j*cw+i];
     if(edgeWeight(i-LX,j+FZ)>.98f&&(u.floor>.85f?0:u.source>.36f?2:1)==z)cells++;
   }
   printf("zone %d area_m2 %lld <0.5m %lld <1m %lld other %lld pits %lld\n",z,cells*4,counts[z][0],counts[z][1],counts[z][2],counts[z][3]);
 }
 return fclose(file);
}
