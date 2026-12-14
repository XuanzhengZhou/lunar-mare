#include "world.hpp"
#include "geo.hpp"
#include "fine.hpp"
#include "horizon.hpp"

#include "dust.hpp"
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <string>
struct Frame{
  float x,z,y,yaw,cy,f,ortho,az,dawn,iris,pulse,kind,time;
};
static Surface *m;
inline int mirror(int x){x&=(2*W-1);return (x>=W?2*W-1-x:x);}
inline Surface& at(int x,int z){return m[clamp(z,0,H-1)*W+mirror(x)];}
inline float height(float x,int z){
 int j=floorf(x);return lerp1(at(j,z).y,at(j+1,z).y,x-j);
}
constexpr int SIZE=1024;
float detail[12][SIZE*SIZE];
static void stone(){
 for(int i=0;i<SIZE*SIZE;i++)detail[0][i]=hash1(i,786)*2-1;
 for(int i=0;i<4800;i++){
    int x=hash1(i,413)*SIZE,z=hash1(i,784)*SIZE,r=1+5*powf(hash1(i,29),6);
    for(int u=-r;u<=r;u++)for(int v=-r;v<=r;v++){
       float q=sqrtf((u*u+v*v)/(r*r*1.f));
       if(q<=1)detail[0][((z+v)&1023)*1024+((x+u)&1023)]+=1.25f*(u*.77f-v*.23f)/r;
    }
 }
 for(int j=1;j<11;j++){
   int l=SIZE>>j;
   for(int z=0;z<l;z++)for(int x=0;x<l;x++){
      float *p=detail[j-1]+4*l*z+2*x;
      detail[j][l*z+x]=.25f*(*p+p[1]+p[2*l]+p[2*l+1]);
   }
 }
}
inline float tex(float x,float z,int lod){
 int n=SIZE>>lod;
 int i=floorf(x),j=floorf(z);float u=x-i,v=z-j;
 const float *a=detail[lod]+(j&(n-1))*n,*b=detail[lod]+((j+1)&(n-1))*n;
 int l=i&(n-1),r=(i+1)&(n-1);
 return lerp1(lerp1(a[l],a[r],u),lerp1(b[l],b[r],u),v);
}
struct RGB{float r,g,b;};
inline RGB rgb(float night,float day,float mix){
  float tint=1-mix;
  return {night*(.964f+.079f*tint)+day,night*(.974f+.032f*tint)+day,night*(1-.051f*tint)+day};
}
struct Light{float cold,warm;};
inline Light blend(Light a,Light b,float t){return {lerp1(a.cold,b.cold,t),lerp1(a.warm,b.warm,t)};}
constexpr float ALPHA=.00465f;
#include "optics.hpp"
#include "ghost.hpp"
inline Light lighting(const Surface& v,const Frame& c){
 if(c.dawn<=0)return {v.cold,0};
 float visible=smooth(.5f+.5f*(c.az-v.limit)/ALPHA);
 float a=(v.key&65535)*(1.f/24000);
 float b=(v.key>>16)*(1.f/8192)-4;
 float projected=max(0.f,(c.az-b)/sqrtf(1+c.az*c.az));
 float direct=visible*a*a*projected;
 // Photographic curve after combining low fill and direct irradiance.
 float fill=.485f*v.cold+.045f*a;
 float value=sqrtf(fill*fill+direct*2.07f);
 return {lerp1(v.cold,fill,c.dawn),(value-fill)*(.35f+.65f*sqrtf(c.dawn))};
}
inline Light light(float x,int z,const Frame& c){
 int j=floorf(x);
 return blend(lighting(at(j,z),c),lighting(at(j+1,z),c),x-j);
}
inline float tone(float x){
  x+=.68f*x*max(0.f,1-x/.67f)/(1+3*x);
  float a=max(0.f,x-.58f);return min(x,.58f)+.337f*a/(.313f+a);
}
inline float rim(float x,float z,float y,float *critical=nullptr){
 float angle=-100;
 for(int j=int(z)+1;j<H;j++){
   float t=(height(x,j)-y)/(j-z);
   if(t>angle){angle=t;if(critical)*critical=j;}
 }
 return angle;
}
struct Column{
 float lit,sky,disk;
};
inline uint16_t fix(float x){return (uint16_t)min(65535.f,max(0.f,x*65535+.5f));}
#include "sky.hpp"
#include "eclipse.hpp"
#include "path.hpp"
inline Fine ground(float x,int j,float distance){
 int l=j/F;
 float u=(j%F)/float(F),z=l+u;
 float wt=edgeWeight(x-CX,z-CZ)*smooth((630-distance)/184.f);
 int iz=j-(CZ+FZ)*F;
 float a=(x-CX+LX)*F;
 Fine q{};
 if(wt>0&&iz>0&&iz<FV-1&&a>=1&&a<FU-2){
   auto f=detailMap+size_t(iz)*FU+int(a);
   float v=a-int(a);
   q={lerp1(f->y,f[1].y,v),lerp1(f->cold,f[1].cold,v)/48000.f,wt*lerp1(f->slope,f[1].slope,v)/94.f,lerp1(-.12f,lerp1(f->horizon,f[1].horizon,v)/108.f,wt)};
   if(wt>=1)return q;
 }else {wt=0;q.horizon=-.12f;}
 auto row=[&](int t){int ix=floorf(x);return lerp1(at(ix,t).cold,at(ix+1,t).cold,x-ix);};
 q.y=lerp1(lerp1(height(x,l),height(x,l+1),u),q.y,wt);
 q.cold=lerp1(lerp1(row(l),row(l+1),u),q.cold,wt);
 return q;
}
inline Light relight(Fine v,float x,int j,const Frame& c){
 if(c.dawn<=0)return {v.cold,0};
 int l=j/F;float u=(j%F)/float(F);
 auto r=blend(light(x,l,c),light(x,l+1,c),u);
 r.cold+=(1-.515f*c.dawn)*(v.cold-lerp1(lerp1(at(int(x),l).cold,at(int(x)+1,l).cold,x-int(x)),lerp1(at(int(x),l+1).cold,at(int(x)+1,l+1).cold,x-int(x)),u));
 r.warm*=clamp(1-1.61f*v.slope,.35f,1.64f)*(.49f+.51f*smooth(.90f+7*(c.az-v.horizon)));
 return r;
}
#include "stellar.hpp"
static void draw(Frame c,int w,int h,int ss,uint16_t* out,int nt){
 int width=w*ss,n=h*ss;
 float A=sinf(c.yaw),B=cosf(c.yaw);
 float xx=CX+c.x,zz=CZ+c.z;
 auto stars=projectStars(c,width,n,ss);
 bool ort=false;
 float sx=.5f*w-h*c.f*A/B,sy=h*(c.cy-c.f*c.az/B),sr=ALPHA*h*c.f/B;
 Optic lens;if(!ort && c.kind>=42){contactRidge(c);eclipse(c);lens.expose(c,w,h);}
 bool nearStone=c.time<1266||c.time>=18546;
 if(nearStone)drawStones(c,width,n);
 Glass glass;glass.prepare(lens,c,w,h,c.pulse);
 #pragma omp parallel num_threads(nt)
 {
 vector<RGB> sum(h);vector<Sample> mesh(n);
 #pragma omp for schedule(dynamic,12)
 for(int X=0;X<w;X++){
    fill(sum.begin(),sum.end(),RGB{0,0,0});
    for(int l=0;l<ss;l++){
       float u=((X*ss+l+.5f)-width*.5f)/n;
       float dx,dz,startx,startz;
       if(!ort){
          dx=A+B*u/c.f; dz=B-A*u/c.f;startx=xx;startz=zz;
       }else{
          dx=A;dz=B;
          startx=xx+u*c.ortho*B-2.4f*c.ortho*A;
          startz=zz-u*c.ortho*A-2.4f*c.ortho*B;
       }
       int first=max(0,(int)floorf(startz)+1),last=H-1;
       if(ort)last=min(H-1,int(ceilf(startz+3.64f*c.ortho*dz)));
       float prevY=2.f*n,prevD=0;
       int remaining=n;
       Light prevC={.1f,0};
       float q=1.f/dz;
       float nf=n*c.f;
       float up=ort?cosf(c.cy)*n/c.ortho:0,along=ort?sinf(c.cy)*n/c.ortho:0;
       float shift=ort?.5f*n+along*2.4f*c.ortho:n*c.cy;
       rubble(mesh,dx,dz,c,nf,shift);
       if(nearStone)for(int k=0;k<n;k++){
          auto& rock=foreground[(X*ss+l)*n+k];
          if(rock.d<mesh[k].d)mesh[k]=rock;
       }
       int begin=int(startz*F)+1,previous=begin;
       Fine prior{};
       for(int j=begin;j<=last*F;j+=(j%F||(j/float(F)-startz)*q<630)?1:F){
          float d=(j/float(F)-startz)*q;
          float x=startx+dx*d;
          if(x<1||x>=W-2)break;
          bool sub=d<=630||j%F;
          Fine terrain=sub?ground(x,j,d):Fine{height(x,j/F),0};
          float y=terrain.y;
          float ys=ort?shift-d*along-y*up:shift+nf*(c.y-y)/d;
          if(ys<remaining-.5f){
            float inv=1.f/max(.0000001f,prevY-ys);
            Light curr=sub?relight(terrain,x,j,c):light(x,j/F,c);
            if(j>begin)prevC=(prevD<=630||previous%F)?relight(prior,startx+prevD*dx,previous,c):light(startx+prevD*dx,previous/F,c);
            else prevC=curr;
            int limit=clamp(int(ceilf(ys-.5f)),0,remaining);
            float slope=abs((d-prevD)*inv);
            for(int v=remaining-1;v>=limit;--v){
               float k=sat((prevY-(v+.5f))*inv);
               Light shade=blend(prevC,curr,k);
               float depth=ort?lerp1(prevD,d,k):prevD*d/max(.0001f,lerp1(d,prevD,k));
               // The footprint restricts high-frequency relief; the world coordinates do not depend on time.
               float px=ort?c.ortho/n:depth/nf;
               float extent=.5f*max(px,min(5*px,.61f*slope));
               float cell=1;
               int lod=0;
               if(extent<.58f){
                  // Sampling in local world space; derivatives in units per subpixel.
                  float surf=c.y-((v+.5f)-shift)*depth/nf;
                  float X=c.x+dx*depth,Z=c.z+dz*depth;
                  float footprint=max(px,min(4.5f*px,.51f*slope));
                  auto filtered=[&](float a,float b,float freq){
                     float f=footprint*freq;
                     int l=0;float cc=freq;
                     while(f>1.65f&&l<8){l++;f*=.5f;cc*=.5f;}
                     a*=cc;b*=cc;
                     return lerp1(tex(a-.5f,b-.5f,l),tex(.5f*a-.5f,.5f*b-.5f,l+1),sat((f-.825f)/.825f));
                  };
                  float t=Z+.44f*surf;
                  float mantle=field(.113f*X,.113f*Z,512);
                  float grain=filtered(X,t,16);
                  float coarse=filtered(X,t,2.28f);
                  float mineral=filtered(.91f*X+.414f*t,.91f*t-.414f*X,6.4f);
                  float grit=footprint<.14f?filtered(.728f*X+.686f*t,.728f*t-.686f*X,48.f):0.f;
                  float strength=.97f+.19f*mantle;
                  float detailK=clamp(1.f+strength*(.31f*grain+.071f*coarse+.133f*mineral+.455f*grit)*smooth((.58f-extent)/.25f),.47f,1.61f);
                  float f=footprint*48;
                  while(f>1.65f&&lod<8){f*=.5f;cell*=.5f;lod++;}
                  float tx=X*48*cell,tz=t*48*cell;
                  auto micro=dust::mix(dust::sample(tx-.5f,tz-.5f,lod),dust::sample(tx*.5f-.5f,tz*.5f-.5f,lod+1),sat((f-.825f)/.825f));
                  // On sun-facing scarps the old z + .63*y projection collapses.
                  // Blend into a solid material, with octave cutoffs based on surface footprint.
                  float gradient=(y-prior.y)/max(.0001f,d-prevD);
                  float cliff=0;
                  if(abs(gradient)>.36f||c.dawn>0){
                    float X=startx+dx*depth;
                    int Z=int(startz+dz*depth);
                    float sx=height(X+1,Z)-height(X-1,Z);
                    float sz=height(X,Z+1)-height(X,Z-1);
                    cliff=(.84f+.16f*c.dawn)*smooth((sx*sx+sz*sz-1.04f)*.43f)*smooth((abs(gradient)-.36f)*3.5f+c.dawn);
                  }
                  if(cliff>0){
                    V pos={startx+dx*depth-CX,surf,startz+dz*depth-CZ};
                    float span=max(px,slope*sqrtf(1+gradient*gradient));
                    float ridge=volume(pos*1.78f,831);
                    float flakes=volume(pos*4.46f,975);
                    float dust=volume(pos*9.2f,278)*smooth(2-8*span)+.72f*volume(pos*19.6f,63)*smooth(2-16*span);
                    float chip=smooth((flakes+.4f*ridge-.42f)*4);
                    float fracture=volume(pos*.54f,256)+.22f*ridge;
                    float seam=smooth((.105f-abs(fracture)) * 12);
                    float bedding=volume(V{pos.x*.14f,pos.y*1.17f,pos.z*.19f},84);
                    seam*=smooth(.43f+.88f*bedding);
                    float mat=clamp(1+.21f*bedding+.15f*fracture+.25f*ridge+.30f*flakes+.35f*dust-.26f*chip-.37f*seam,.23f,1.68f);
                    detailK=lerp1(detailK,mat,.91f*cliff);
                  }
                  float weight=strength*(1-.86f*cliff)*1.07f*smooth(1-extent/.58f);
                  detailK=lerp1(1.f,detailK,.76f+.24f*smooth(1-slope*1.8f));
                  shade.cold*=detailK*(1+weight*micro.side);
                  shade.warm*=detailK*(1+weight*micro.sun);
               }
               float wx=.5f*(startx+dx*depth),wz=.5f*(startz+dz*depth);
               float g=tex(wx*1.43f+22000,wz*1.43f+2000,0);
               float stoneTone=1+(.079f+.036f*c.dawn)*g*sat(1.29f-extent*.96f)*smooth(1.4f-slope*.45f);
               float pigment=.014f*field(wx/240,wz/240,58)+.010f*field(wx/61,wz/61,86);
               // Low contrast earthshine bounce in the powder, modulated in world space.
               float scatter=(1-c.dawn)*.10f;
               float regolith=shade.cold+scatter*(.188f-shade.cold)*smooth(shade.cold/.093f);
               RGB a=rgb(regolith*stoneTone,shade.warm*stoneTone,c.dawn);
               a.r*=1+pigment; a.b*=1-pigment;
               if(mesh[v].d<depth)a=mesh[v].color;
               auto& row=sum[v/ss];
               row.r+=tone(a.r);row.g+=tone(a.g);row.b+=tone(a.b);
            }
            remaining=limit;
            if(!remaining)break;
          }
          previous=j;prior=terrain;prevY=ys;prevD=d;
       }
       // Advance into the measured mare outside the 16 km foreground.
       if(remaining){
         int beginFar=int((zz+dz*prevD)/horizon::step)+1;
         Light oldLight=light(startx+dx*prevD,previous/F,c);
         for(int j=beginFar;j<horizon::nz && remaining;j++){
           float d=(j*horizon::step-zz)*q;
           float x=c.x+dx*d;
           if(abs(x)>32750)break;
           float u=x/horizon::step+horizon::nx/2;
           auto a=horizon::grid.data()+j*horizon::nx+int(u);
           float y=lerp1(a->y,a[1].y,u-int(u));
           float ys=shift+nf*(c.y-y)/d;
           if(ys<remaining-.5f){
             Light curr=blend(lighting(*a,c),lighting(a[1],c),u-int(u));
             if(j>beginFar){
               float v=(c.x+dx*prevD)/horizon::step+horizon::nx/2;
               auto b=horizon::grid.data()+(j-1)*horizon::nx+int(v);
               oldLight=blend(lighting(*b,c),lighting(b[1],c),v-int(v));
             }
             int stop=clamp(int(ceilf(ys-.5f)),0,remaining);
             for(int v=remaining-1;v>=stop;v--){
               float k=sat((prevY-v-.5f)/max(.00001f,prevY-ys));
               Light li=blend(oldLight,curr,k);
               float dep=lerp1(prevD,d,k);
               float dust=1+.083f*tex(14000+(c.x+dep*dx)*.24f,6000+(c.z+dep*dz)*.24f,0)*smooth(1-dep/nf*.19f);
               RGB a=rgb(li.cold*dust,li.warm*dust,c.dawn);
               // The horizon pass must obey the same z-buffer as the local terrain.
               if(mesh[v].d<dep)a=mesh[v].color;
               auto& row=sum[v/ss];
               row.r+=tone(a.r);row.g+=tone(a.g);row.b+=tone(a.b);
             }
             remaining=stop;
           }
           prevD=d;prevY=ys;
         }
       }
       for(auto star:stars[X*ss+l]){
          for(int v=max(0,int(star.y-star.width));v<min(remaining,int(star.y+star.width+1));++v){
            if(mesh[v].d<1e8f)continue;
            float t=(v+.5f-star.y)*star.inv;
            float k=expf(-.5f*t*t)+star.halo*expf(-.08f*t*t);
            auto& row=sum[v/ss];
            row.r+=star.flux.r*k;row.g+=star.flux.g*k;row.b+=star.flux.b*k;
          }
       }
       for(int v=0;v<remaining;v++){
          auto& row=sum[v/ss];
          RGB hue=sky(dx,(shift-v-.5f)/nf,dz,c);
          float a=hue.r,b=hue.g,d=hue.b;
          float rx=(X+(l+.5f)/ss-sx)/sr,ry=((v+.5f)/ss-sy)/sr;
          float radius=rx*rx+ry*ry;
          if(c.kind>=42 && !ort && radius<1){
            a=b=d=.99f-.045f*radius;
          }
          if(mesh[v].d<1e8f){auto m=mesh[v].color;a=tone(m.r);b=tone(m.g);d=tone(m.b);}
          row.r+=a;row.g+=b;row.b+=d;
       }
    }
    float uv=(X-.5f*w)/w;
    for(int y=0;y<h;y++){
       float v=(y-.5f*h)/h;
       auto a=sum[y];
       float s=(1-.31f*(uv*uv+v*v))/(ss*ss);
       RGB ghost=glass.sample(X+.5f,y+.5f);
       float glare=lens.filter(X+.5f,y+.5f,c.pulse);
       float q=(hash1(X,y,1)-.5f)*.00078f;
       uint16_t* p=out+(y*w+X)*3;
       p[0]=fix((1-(1-s*a.r)*(1-glare)*(1-ghost.r)+q)*c.iris);
       p[1]=fix((1-(1-s*a.g)*(1-glare)*(1-ghost.g)+q)*c.iris);
       p[2]=fix((1-(1-s*a.b)*(1-glare)*(1-ghost.b)+q)*c.iris);
    }
 }
 }
}
static void readterrain(){
 int fd=open("build/mare.bin",O_RDONLY);
 if(fd<0){perror("build/mare.bin");exit(2);}
 m=(Surface*)mmap(nullptr,sizeof(Surface)*N,PROT_READ,MAP_SHARED,fd,0);
 close(fd);
 if(m==MAP_FAILED)exit(3);
}
int main(int argc,char**argv){
 readterrain();
 int fd=open("build/fine.bin",O_RDONLY);if(fd<0)return 3;
 detailMap=(Packed*)mmap(nullptr,sizeof(Packed)*FU*FV,PROT_READ,MAP_SHARED,fd,0);close(fd);
 if(detailMap==MAP_FAILED)return 3;
 FILE* file=fopen("build/blocks","rb");if(!file)return 3;
 Block b;while(fread(&b,sizeof(Block),1,file))blocks.push_back(b);fclose(file);
 horizon::build();carve();stone();dust::init();
 tangent0=contactRidge(rawFlight(13999));fprintf(stderr,"contact %.7f\n",tangent0);
 if(string(argv[1])=="motion"){
   for(int j=0;j<19923;j++){
    auto a=flight(j);
    printf("%d %.8f %.8f %.8f %.8f %.8f %.8f\n",j,a.x,a.y,a.z,a.yaw,a.cy,a.f);
   }
   return 0;
 }
 if(string(argv[1])=="check"){
  float lowest=1e9;int where=0;
  for(int i=0;i<19923;i++){
    Frame c=flight(i);
    float row=(c.z+CZ)*F;
    int j=floorf(row);
    float gap=c.y-lerp1(ground(c.x+CX,j,0).y,ground(c.x+CX,j+1,0).y,row-j);
    if(gap<lowest)lowest=gap,where=i;
    if(((i>=18546 && i<19600)||(i>=13998&&i<=14150)) && getenv("TAIL")){
      Optic lens;contactRidge(c);eclipse(c);lens.expose(c,1280,720);
      printf("sun %d %.3f\n",i,lens.power);
    }
    if(i%600==0||i==7329||i==7936||i==13999||i==13740){
      float limit=-1e5;
      for(int j=1;j<600;j++)limit=max(limit,height(CX+c.x+j*.33116f,CZ+c.z+j)-.473f*j);
      printf("%d  xyz %.1f %.1f %.1f Earth margin %.2f ground %.2f\n",i,c.x,c.y,c.z,c.y-limit,gap);
    }
  }
  fprintf(stderr,"minimum clearance %.2f at %d\n",lowest,where);return 0;
 }
 int count=19923;
 vector<Frame> track(count);for(int i=0;i<count;i++)track[i]=flight(i);
 int w=atoi(argv[1]),h=w*9/16,ss=atoi(argv[2]),nt=atoi(argv[3]),lo=atoi(argv[4]),hi=min(count,atoi(argv[5]));
 vector<uint16_t> frame(w*h*3);
 vector<uint16_t> buf(w*h*3);vector<int> todo;
 if(argc>6){for(int j=6;j<argc;++j)todo.push_back(atoi(argv[j]));}
 else for(int j=lo;j<hi;j++)todo.push_back(j);
 double begin=omp_get_wtime();int done=0;
 for(int i:todo){
   if(i<0||i>=count)return 6;

   if(getenv("QUICK")||abs(track[max(0,i-1)].f-track[min(count-1,i+1)].f)>.15f||i==0||i+1>=count||abs(track[i-1].z-track[i+1].z)>20||abs(i-13999)<2)
       draw(track[i],w,h,ss,frame.data(),nt);
   else {
       // A short shutter: two subframes offset by 1/600 second on either side.
       for(int dir:{-1,1}){
          Frame c=track[i],e=track[i+dir];
          c.x=lerp1(c.x,e.x,.10);c.y=lerp1(c.y,e.y,.10);c.z=lerp1(c.z,e.z,.10);
          c.yaw=lerp1(c.yaw,e.yaw,.10);c.cy=lerp1(c.cy,e.cy,.10);
          c.f=lerp1(c.f,e.f,.10);c.time=lerp1(c.time,e.time,.10);
          draw(c,w,h,ss,dir<0?frame.data():buf.data(),nt);
       }
       #pragma omp parallel for num_threads(nt)
       for(int j=0;j<w*h*3;j++)frame[j]=(int(frame[j])+int(buf[j])+1)/2;
   }
   if(fwrite(frame.data(),1,frame.size()*2,stdout)!=frame.size()*2)return 7;
   done++;
   if(!(done%120)||done==int(todo.size())){
     double t=omp_get_wtime()-begin;
     fprintf(stderr,"%d/%d  frame=%d  secs=%.2f fps=%.2f\n",done,(int)todo.size(),i,t,done/t);
   }
 }
}
