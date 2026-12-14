// Subgrid relief, baked once for the two incident light directions.
namespace dust {
constexpr int D=4096;
struct Pair {float side,sun;};
static vector<Pair> mip[11];
inline Pair mix(Pair a,Pair b,float t){return {lerp1(a.side,b.side,t),lerp1(a.sun,b.sun,t)};}
inline void init(){
 vector<float> h(D*D);
 auto at=[&](int x,int z)->float&{return h[(z&(D-1))*D+(x&(D-1))];};
 for(int i=0;i<D*D;i++)h[i]=.095f*(hash1(i,739)-.5f);
 for(int i=0;i<126000;i++){
   int x=D*hash1(i,311),z=D*hash1(i,312);
   bool pit=i%41==0;
   float r=1.55f+(pit?6:2.2f)*powf(hash1(i,313),4);
   float angle=hash1(i,314)*6.283f,c=cosf(angle),s=sinf(angle);
   float strength=(.14f+.24f*hash1(i,315))*r*(.8f+.5f*field(x*.014f,z*.014f,37));
   int e=ceilf(r*1.35f);
   for(int j=-e;j<=e;j++)for(int k=-e;k<=e;k++){
     float u=(k*c+j*s)/r,v=(j*c-k*s)/r;
     float d=sqrtf(u*u+1.14f*v*v);
     float a=pit?(.06f*smooth(1-abs(d-.93f)*3)-.45f*smooth(1-d*d)):
       sat(min({1.35f-1.5f*abs(u)-.58f*abs(v),1.3f-2*abs(v)+.33f*u,.8f+.42f*v-.44f*u}));
     at(x+k,z+j)+=strength*a;
   }
 }
 mip[0].resize(D*D);
 for(int z=0;z<D;z++)for(int x=0;x<D;x++){
   float a=at(x,z);
   auto shade=[&](int i,int j,float horizon){
     float b=at(x+i,z+j),slope=(at(x-i,z-j)-b)*.5f;
     float shadow=max({0.f,b-a-horizon,(at(x+3*i,z+3*j)-a)/3-horizon,(at(x+6*i,z+6*j)-a)/6-horizon});
     return clamp(1.42f*slope-.82f*shadow,-.58f,.6f);
   };
   mip[0][z*D+x]={(.68f*shade(0,1,.47f)+.32f*shade(1,1,.58f)),shade(0,1,.033f)};
 }
 for(int l=1;l<=10;l++){
   int d=D>>l;mip[l].resize(d*d);
   for(int z=0;z<d;z++)for(int x=0;x<d;x++){
     Pair* a=mip[l-1].data()+4*d*z+2*x;
     mip[l][z*d+x]=mix(mix(a[0],a[1],.5f),mix(a[2*d],a[2*d+1],.5f),.5f);
   }
 }
}
inline Pair sample(float x,float z,int l){
 int d=D>>l,i=floorf(x),j=floorf(z),a=i&(d-1),b=(i+1)&(d-1);
 auto p=mip[l].data()+(j&(d-1))*d,q=mip[l].data()+((j+1)&(d-1))*d;
 return mix(mix(p[a],p[b],x-i),mix(q[a],q[b],x-i),z-j);
}
}
