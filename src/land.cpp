#include "measured.hpp"
#include "channel.hpp"
#include "impacts.hpp"
#include "floor.hpp"
#include "ledge.hpp"
int main(){
 survey::load();
 vector<float> h(N),al(N),sun(N),earth(N);
 #pragma omp parallel for
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
    float x=i-CX,z=j-CZ,k=field(x/380,z/440,14),w=field(x/126,z/164,989);
    float plain=10*k+3*w+1.25f*field(x/59,z/44,511)+.32f*field(x/16,z/14,35);
    float dist=survey::mixAt(x,z);
    auto cut=channel(x,z);
    float y=lerp1(plain,survey::surface(x,z),dist)+cut.height;
    float slab=field(x/15,z/20,112)+.36f*field(x/6,z/6,8),cliff=cut.ledge;
    h[j*W+i]=y+.085f*field(.4f*x,.4f*z,690)+.04f*(hash1(i,j)-.5f);
    al[j*W+i]=.91f+.09f*k+.055f*w+.07f*field(x/20,z/26,192)+.1f*(hash1(i,j,8)-.5f)+.08f*cliff*slab;
 }
 mt19937 g(752);auto U=[&](){return (g()>>8)*0x1p-24f;};
 auto crater=[&](float x,float z,float r,float age){
    int e=r*1.65f+2;
    for(int b=-e;b<=e;b++)for(int a=-e;a<=e;a++){
      int i=CX+x+a,j=CZ+z+b;if(i<0||i>=W||j<0||j>=H)continue;
      float q=hypotf(a,b)/r;q*=1+.045f*field(4*a/r,4*b/r,35)+.015f*field(11*a/r,11*b/r,74);
      float rim=smooth(1-abs(1-q)*2.5f);
      float mask=1-smooth((j-CZ+2890)/460)*smooth((1640-j+CZ)/400)*smooth((300-abs(i-CX-river(j-CZ)))/100);
      float f=age*(.14f+.86f*mask)*(1-survey::mixAt(i-CX,j-CZ));
      h[j*W+i]+=r*f*(.065f*rim-.3f*sat(1-q*q));
      al[j*W+i]*=1+.13f*rim*f;
    }
 };
 crater(-492,-2710,254,.85f);crater(608,-730,271,.86f);crater(-576,560,310,.7f);
 for(int n=0;n<2200;n++){float u=U();crater(7500*U()-3750,7400*U()-3700,9+111*powf(u,5),.25f+.7f*U());}
 // Projecting lip beside the exit, high enough to catch sunrise before the floor.
 for(int z=1660;z<2160;z++)for(int x=-620;x<-195;x++){
   int i=(CZ+z)*W+CX+x;
   float u=(x+360+12*field(x/38.f,z/52.f,5))/145,v=(z-1900+7*field(z/34.f,x/51.f,324))/93;
   h[i]+=smooth((-195-x)/70.f)*smooth((x+620)/80.f)*smooth((2160-z)/80.f)*smooth((z-1660)/80.f)*37*expf(-u*u-v*v);
 }
 impacts(h,al);
 mantle(h,al);
 outcrops(h,al);
 // Preserve the main outcrop seed, remove uniform piles of metre-scale domes.
 g.discard(245000*4);
 vector<Block> stones;
 auto block=[&](int x,int z,float r,float angle,float burial,int cut){
    int k=(CZ+z)*W+CX+x;
    Block b{};b.p={float(x),h[k]+r*burial,float(z)};b.r=r;b.tint=.78f+.28f*U();
    float c=cosf(angle),s=sinf(angle);
    auto add=[&](float a,float y,float d,float t){b.face[b.count++]={V{a*c-d*s,y,a*s+d*c}.unit(),r*t};};
    for(float a:{-1.f,1.f}){
     add(a,.21f*U()-.1f,0,.90f);add(0,.15f*U(),a,.64f);
     add(.18f*U()-.09f,a,.24f*U()-.12f,.49f+.11f*U());
     for(float d:{-1.f,1.f}){
      add(a,.17f,d,.8f+.17f*U());add(a,1,d,.75f+.19f*U());add(a,-1,d,.63f+.16f*U());
     }
    }
    for(int j=0;j<37;j++){
      float theta=2.4f*j+U()*.45f,dy=2*U()-1,hr=sqrtf(1-dy*dy),dx=hr*cosf(theta),dz=hr*sinf(theta);
      float dist=sqrtf(.87f*dx*dx+.36f*dz*dz+.24f*dy*dy);
      add(dx,dy,dz,(.80f+.25f*U())*dist-.13f*dx*dy+.07f*dz);
    }
    if(cut)add(cut,-.44f*cut,.22f*cut,.25f*cut-.009f);
    stones.push_back(b);
 };
 block(-332,1908,10,.38f,.15f,0);block(-348,1901,6,.54f,.11f,0);
 block(-70,-3390,26,-.61f,.13f,1);block(-69,-3390,25,-.61f,.076f,-1);
 block(-47,-3404,9,.36f,.07f,0);block(-87,-3398,12,.71f,.08f,0);
 // A few mobile clasts reaching the floor. Radius <= .45 cells = 0.90 m.
 for(int j=0;j<202;j++){
   int z=U()*3530-2290,x=river(z)+(U()-.5f)*110;
   if(floorFraction(x,z)<.78f || (z>-1570&&z<-1300))continue;
   block(x,z,.18f+.27f*powf(U(),2),U()*6.28f,-.14f+.20f*U(),0);
 }
 // Fallen fragments around the opening exposure, mostly decimetre scale.
 for(int j=0;j<156;j++){
   float angle=U()*6.283f;
   float run=17+10*U()+24*powf(U(),3);
   float r=.087f+1.06f*powf(U(),6);
   int x=-70+run*cosf(angle),z=-3390+.74f*run*sinf(angle);
   block(x,z,r,angle+.8f*U(),-.15f+.22f*U(),0);
 }
 for(int j=0;j<330;j++){
   int z=U()*5850-3790, x=river(z)+(U()-.5f)*980;
   if((z>-1570&&z<-1300)||floorFraction(x,z)>.01f||z>1350||z<-2900)continue;
   auto sec=channel(x,z);
   if(U()>.05f+.69f*sec.talus+.88f*sec.ledge)continue;
   float r=.32f+(1.4f+2.4f*sec.ledge)*powf(U(),4);
   block(x,z,r,6.28f*U(),-.16f+.22f*U(),0);
 }
 FILE* file=fopen("build/blocks","wb");fwrite(stones.data(),sizeof(Block),stones.size(),file);fclose(file);
 auto roof=h;
 for(auto &b:stones){
  int e=ceilf(b.r*1.6f);
  for(int i=-e;i<=e;i++)for(int j=-e;j<=e;j++){
   V n;float t;
   if(b.hit(b.p+V{float(i),e*2.f,float(j)},{0,-1,0},t,n)){
    int k=(CZ+int(b.p.z)+j)*W+CX+int(b.p.x)+i;
    roof[k]=max(roof[k],b.p.y+2*e-t);
   }
  }
 }
 for(int d=0;d<2;d++){
 #pragma omp parallel for
 for(int i=0;i<W;i++){
   int hull[H],len=0;
   auto idx=[&](int z){return z*W+((i+(d?int(z*.33116f):0))&(W-1));};
   for(int j=H-1;j>=0;j--){
     int k=idx(j);float y=roof[k];
     while(len>1&&(roof[idx(hull[len-1])]-y)*(hull[len-2]-j)<=(roof[idx(hull[len-2])]-y)*(hull[len-1]-j))len--;
     (d?earth:sun)[k]=roof[k]>h[k]+.05f?8.f:len?(roof[idx(hull[len-1])]-y)/(hull[len-1]-j):0;
     hull[len++]=j;
   }
 }}
 vector<Surface> m(N);
 #pragma omp parallel for
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
   int k=j*W+i;float dx=(h[k+(i<W-1)]-h[k-(i>0)])*.5f,dz=(h[k+W*(j<H-1)]-h[k-W*(j>0)])*.5f;
   float norm=1/sqrtf(1+dx*dx+dz*dz);
   float e=earth[k];
   if(i>2&&j>2&&i<W-3&&j<H-3){
     float total=0;
     for(int b=-2;b<=2;b++)for(int a=-1;a<=1;a++)total+=smooth((.495f-earth[k+b*W+a])/.046f);
     e=total/15.f;
   }else e=smooth((.495f-e)/.046f);
   float a=al[k],light=sqrtf(sat((E.y-E.x*dx-E.z*dz)*norm))*e;
   float cold=a*(.042f+.33f*light);
   unsigned pack=(unsigned(clamp(int((dz+4)*8192),0,65535))<<16)|clamp(int(24000*a*sqrtf(norm)),0,65535);
   m[k]={h[k],sun[k],cold,pack};
 }
 file=fopen("build/mare.bin","wb");return fwrite(m.data(),16,N,file)==N?fclose(file):1;
}
