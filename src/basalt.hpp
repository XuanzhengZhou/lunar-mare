// Radial subdivision of the convex cut stones. Interior points are offset
// from the cut so both halves have a closed surface, including their undersides.
inline float volume(V p,int seed){
 int y=floorf(p.y);
 return lerp1(field(p.x,p.z,seed+y),field(p.x,p.z,seed+y+1),smooth(p.y-y));
}
struct Node { V p; float albedo,broken; V normal; };
// Sparse chips, restricted to a subset of a jittered, rotated 3D lattice.
// Radius fits wholly inside the cell so the unoccupied matrix is continuous.
inline float vesicle(V p,float abundance,float filter,V light){
 int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);
 float q=hash1(x,y,3617u+unsigned(z)*37u);
 if(q>abundance)return 0;
 V offset={p.x-x-.32f-.36f*hash1(x,y,z),p.y-y-.32f-.36f*hash1(z,x,y+154),p.z-z-.32f-.36f*hash1(y,z,x+153)};
 float radius=.087f+.15f*hash1(y,x,z+994);
 float r2=offset.dot(offset)/(radius*radius);
 if(r2>1.53f)return 0;
 float rim=smooth(1-abs(r2-.92f)*2.5f);
 return smooth(1.55f-filter/radius)*(.28f*rim*offset.dot(light)/radius-.49f*smooth((1-r2)*1.85f));
}
struct StoneMesh{int res;vector<Node> vertices;};
static vector<StoneMesh> chunks;
static bool hero(const Block& b){return b.p.z<-3300&&b.p.z>-3450&&abs(b.p.x+70)<55&&b.r>=8;}
inline void carve(){
 vector<const Block*> large;
 for(auto& b:blocks)if(hero(b))large.push_back(&b);
 for(auto& b:blocks)if(hero(b)){
   int R=b.r>18?416:176;
   chunks.emplace_back();auto& m=chunks.back();m.res=R;
   V center={0,0,0};
   for(int k=0;k<5;k++)for(int j=0;j<b.count;j++){
     auto a=b.face[j];center=center-a.n*max(0.f,center.dot(a.n)-a.r+.16f*b.r);
   }
   m.vertices.resize(6*(R+1)*(R+1));
   #pragma omp parallel for schedule(static) num_threads(min(48,omp_get_max_threads()))
   for(int row=0;row<6*(R+1);row++){
    int axis=row/(2*(R+1)),sign=(row/(R+1))%2?1:-1,i=row%(R+1);
    for(int j=0;j<=R;j++){
     float A=2.f*i/R-1,B=2.f*j/R-1,C=sign;
     V n=axis==0?V{C,A,B}:axis==1?V{A,C,B}:V{A,B,C};
     n=n.unit();float d=1e6;
     for(int k=0;k<b.count;k++){auto a=b.face[k];if(a.n.dot(n)>0)d=min(d,(a.r-center.dot(a.n))/a.n.dot(n));}
     V p=center+n*d;
     float u=p.x-.67f*p.z+.25f*p.y,v=p.y+.36f*p.x+.51f*p.z;
     float a=volume(p*.21f,990),f=volume(p*.71f,420),g=volume(p*1.86f,53);
     float joint=smooth(1-abs(.137f*(u-.52f*v)+.27f*a+.056f*f+.03f*g-.73f)*9);
     float spall=smooth((volume(p*.32f,832)+.18f*f-.24f)*4);
     float pit=smooth((volume(p*1.24f,376)-.41f)*4);
     float displacement=(.76f*a+.39f*f+.124f*g-.84f*joint-.60f*spall-.22f*pit);
     float chip=volume(p*3.76f,913);
     float pore=smooth((volume(p*4.36f,491)+.16f*g-.39f)*4);
     displacement+=.056f*chip-.082f*pore+.022f*volume(p*7.18f,692);
     float fracture=smooth(1-abs(.44f*u+.11f*v+.17f*f+.08f*g+.023f*chip-1.3f)*24)*smooth(.4f+.8f*a);
     displacement-=.093f*fracture;
     // Vary the weathering by lithology. Shallow broken seams fade at the skyline.
     float belt=volume(p*.102f,610);
     float vein=.29f*v+.15f*u+.35f*belt+.19f*a+.09f*f+.035f*g;
     float crack=smooth(1-abs(vein-roundf(vein/1.63f)*1.63f)*13)*smooth(.23f+.9f*volume(p*.26f,982));
     float mass=smooth((.31f*b.r-p.y)/(.31f*b.r));
     displacement+=mass*(.26f*belt-.24f*crack-.18f*pore+.065f*g);
     // Blocks on either side of the disrupted exposure share a fabric.
     // Keep the original skyline and the timed notch in the solar disc.
     V pos=(b.p-V{-70,9,-3390})+p;
     V q={.87f*pos.x-.46f*pos.z+.2f*pos.y,.34f*pos.x+.90f*pos.y+.34f*pos.z,
          .36f*pos.x-.45f*pos.y+.82f*pos.z};
     float host=volume(V{q.x*.084f,q.y*.133f,q.z*.095f},417);
     float band=volume(V{q.x*.17f,q.y*.46f,q.z*.18f},841);
     float matrix=volume(V{q.x*.38f,q.y*.79f,q.z*.5f},987);
     float broken=smooth(.32f+.92f*host+.63f*band+.42f*matrix+.46f*joint+.17f*spall);
     float fault=q.y-.12f*q.x-.38f*q.z+1.5f*host+.48f*matrix+.11f*g;
     float seam=smooth(1-abs(fault-1.24f)*3.6f)*smooth(.49f+1.3f*band+.17f*f);
     float edge=smooth(.56f+2.5f*band+.82f*host+.47f*matrix);
     float scallop=smooth((matrix+.33f*band+.1f*g-.32f)*6);
     float face=.37f*host+.24f*band+.18f*a+.082f*matrix+.052f*f+.024f*g+.012f*chip;
     face+=.21f*edge-.73f*joint-.39f*seam-.14f*fracture;
     face+=broken*(.24f*f+.08f*g-.34f*scallop-.16f*pit-.21f*crack-.072f*pore+.026f*chip);
     float body=b.r>18?smooth((.29f*b.r-p.y)/(.18f*b.r)):0.f;
     displacement=lerp1(displacement,face,body);
     float taper=smooth((d/b.r-.11f)*4)*min(1.f,b.r*.084f);
     V world=b.p+p+n*(taper*displacement);
     float cavity=1-.31f*crack*mass+.085f*belt-.25f*spall-.12f*pit-.11f*pore;
     cavity=lerp1(cavity,1-.3f*seam-.25f*scallop*broken-.12f*crack*broken,body);
     for(auto ptr:large)if(&b!=ptr){
       auto& other=*ptr;
       V local=world-other.p;
       if(local.dot(local)>2.25f*other.r*other.r)continue;
       float gap=-1e6f;
       for(int plane=0;plane<other.count;plane++){
         auto a=other.face[plane];
         gap=max(gap,local.dot(a.n)-a.r);
         if(gap>2.8f)break;
       }
       cavity*=.63f+.37f*smooth((gap+.45f)/3.25f);
     }
     float albedo=1+.14f*a+.11f*f+.08f*g-.49f*joint-.17f*pit+.07f*chip-.19f*pore-.39f*fracture;
     float fresh=1+.13f*host+.073f*edge+.08f*band+.064f*matrix-.39f*joint-.27f*fracture;
     fresh+=broken*(.091f*g-.16f*pit-.15f*pore+.065f*chip-.09f*spall);
     albedo=lerp1(albedo,fresh,body);
     m.vertices[row*(R+1)+j]={world,b.tint*cavity*clamp(albedo,.18f,1.55f),b.r>18?broken:.55f,{}};
    }
   }
   // Estimate broad facet normals and self-occlusion from real neighbouring
   // displaced vertices. Only position is read from surrounding nodes.
   #pragma omp parallel for schedule(static) num_threads(min(48,omp_get_max_threads()))
   for(int row=0;row<6*(R+1);row++){
     int i=row%(R+1);
     for(int j=0;j<=R;j++){
       int k=row*(R+1)+j;
       auto& node=m.vertices[k];
       auto slope=[&](int idx,int stride){
         return m.vertices[k+min(3,R-idx)*stride].p-m.vertices[k-min(3,idx)*stride].p;
       };
       V e=slope(i,R+1),f=slope(j,1);
       V n={e.y*f.z-e.z*f.y,e.z*f.x-e.x*f.z,e.x*f.y-e.y*f.x};
       n=n*((n.dot(node.p-b.p-center)<0?-1.f:1.f)/sqrtf(max(1e-15f,n.dot(n))));
       node.normal=n;
       float cavity=0;
       for(int step:{3,10,25}){
         if(min({i,j,R-i,R-j})<step)continue;
         for(int du:{step,-step,step*(R+1),-step*(R+1)}){
           V v=m.vertices[k+du].p-node.p;
           cavity+=sat(n.dot(v)/sqrtf(max(1e-14f,v.dot(v)))-.075f);
         }
       }
       node.albedo*=max(.53f,1-.138f*cavity);
     }
   }
 }
}
struct Screen{float x,y,z;};
static vector<Sample> foreground;
inline void drawStones(Frame c,int w,int h){
 const int nt=min(64,omp_get_max_threads());
 foreground.resize(size_t(w)*h);
 #pragma omp parallel for num_threads(nt) schedule(static)
 for(int x=0;x<w;x++)fill_n(foreground.data()+size_t(x)*h,h,Sample{1e9f,{}});
 float s=sinf(c.yaw),b=cosf(c.yaw),nf=c.f*h;
 V eye={c.x,c.y,c.z};
 // Assign each vertical strip to one worker. Triangles spanning a strip
 // boundary are clipped there; each strip traverses the same primitive order.
 constexpr int strip=16,patch=16;
 const int count=(w+strip-1)/strip;
 for(const auto& obj:chunks){
   int R=obj.res;const auto& nodes=obj.vertices;
   vector<Screen> projected(nodes.size());
   #pragma omp parallel for num_threads(nt) schedule(static)
   for(size_t i=0;i<nodes.size();i++){
     auto p=nodes[i].p-eye;float d=p.x*s+p.z*b;
     float f=nf/max(1.e-5f,d);
     projected[i]={w*.5f+f*(p.x*b-p.z*s),h*c.cy-f*p.y,d};
   }
   vector<vector<int>> bins(count);
   for(int face=0;face<6;face++)for(int i=0;i<R;i+=patch)for(int j=0;j<R;j+=patch){
     int offset=(face*(R+1)+i)*(R+1)+j;
     float left=w,right=-1,top=h,bottom=-1;
     for(int a=0;a<=patch;a++)for(int v=0;v<=patch;v++){
       auto p=projected[offset+a*(R+1)+v];
       left=min(left,p.x);right=max(right,p.x);
       top=min(top,p.y);bottom=max(bottom,p.y);
     }
     if(left>=w||right<0||top>=h||bottom<0)continue;
     for(int t=int(max(0.f,left))/strip;t<=int(min(float(w-1),right))/strip;t++)
       bins[t].push_back(offset);
   }
   #pragma omp parallel for num_threads(nt) schedule(dynamic,1)
   for(int t=0;t<count;t++){
     int start=t*strip,stop=min(w,start+strip);
     auto tri=[&](int i,int j,int k){
       auto a=projected[i],q=projected[j],d=projected[k];
       if(min({a.z,q.z,d.z})<=0)return;
       float left=min({a.x,q.x,d.x}),right=max({a.x,q.x,d.x});
       if(left>=stop||right<start)return;
       int l=max(start,int(left)),r=min(stop-1,int(right));
       int top=max(0,int(min({a.y,q.y,d.y}))),end=min(h-1,int(max({a.y,q.y,d.y})));
       if(top>end)return;
       float u=q.x-a.x,v=q.y-a.y,x=d.x-a.x,y=d.y-a.y,det=u*y-v*x;
       if(abs(det)<1e-6f)return;
       V e=nodes[j].p-nodes[i].p,f=nodes[k].p-nodes[i].p;
       V n{e.y*f.z-e.z*f.y,e.z*f.x-e.x*f.z,e.x*f.y-e.y*f.x};
       n=n*((n.dot(nodes[i].p-eye)>0?-1.f:1.f)/sqrtf(max(1e-22f,n.dot(n))));
       auto illuminate=[&](const Node& node){
         V normal=node.normal;
         // Keep hard creases. A small area of smooth, exposed host rock
         // should not reflect a full-strength glint from each triangle.
         float t=(.79f-.34f*node.broken)*smooth((normal.dot(n)-.16f)*2);
         V v=n+(normal-n)*t;
         float sun=max(0.f,v.z+c.az*v.y),earth=max(0.f,v.dot(E));
         float bounce=.154f+.061f*v.y-.039f*v.x;
         return node.albedo*((bounce+.38f*sqrtf(earth))*(1-.69f*c.dawn)+c.dawn*sqrtf(sun)*1.04f);
       };
       float li=illuminate(nodes[i]),lj=illuminate(nodes[j]),lk=illuminate(nodes[k]);
       float grazing=1/sqrtf(max(.095f,abs(n.dot(eye-nodes[i].p))/a.z));
       float inv=1/det;
       for(int X=l;X<=r;X++)for(int Y=top;Y<=end;Y++){
         float A=X+.5f-a.x,B=Y+.5f-a.y,alpha=(A*y-B*x)*inv,beta=(B*u-A*v)*inv;
         if(alpha<-.00001f||beta<-.00001f||alpha+beta>1.00001f)continue;
         float w0=(1-alpha-beta)/a.z,w1=alpha/q.z,w2=beta/d.z;
         float z=1/(w0+w1+w2);
         auto& out=foreground[X*h+Y];if(z>=out.d)continue;
         float al=(li*w0+lj*w1+lk*w2)*z;
         float wear=(nodes[i].broken*w0+nodes[j].broken*w1+nodes[k].broken*w2)*z;
         // Defer the 3D material until the nearest triangle is known.
         out={z,{al,wear,grazing}};
       }
     };
     for(int offset:bins[t])for(int i=0;i<patch;i++)for(int j=0;j<patch;j++){
       int k=offset+i*(R+1)+j;
       tri(k,k+1,k+R+1);tri(k+1,k+R+1,k+R+2);
     }
   }
 }
 #pragma omp parallel for num_threads(nt) schedule(dynamic,8)
 for(int X=0;X<w;X++){
   float u=(X+.5f-w*.5f)/nf;
   V ray={s+b*u,0,b-s*u};
   for(int Y=0;Y<h;Y++){
     auto& out=foreground[X*h+Y];float z=out.d;
     if(z>=1e8f)continue;
     ray.y=(h*c.cy-Y-.5f)/nf;
     V p=eye+ray*z;
     int row=floorf(CZ+p.z);
     float soil=lerp1(height(CX+p.x,row),height(CX+p.x,row+1),CZ+p.z-row);
     float contact=.30f+.70f*smooth((p.y-soil+.13f)/2.35f);
     V local=(eye-V{-70,9,-3390})+ray*z;
     float size=z/nf*out.color.b;
     float wear=out.color.g;
     V q={.87f*local.x-.46f*local.z+.2f*local.y,.34f*local.x+.90f*local.y+.34f*local.z,
          .36f*local.x-.45f*local.y+.82f*local.z};
     float shard=volume(V{q.x*1.62f,q.y*3.36f,q.z*2.3f},147);
     float grit=volume(local*5.6f,23)+.74f*volume(local*11.7f,477)*smooth(2.f-size*12.8f);
     if(size<.085f)grit+=smooth(2.f-23.6f*size)*.60f*volume(local*21.1f,27);
     if(size<.054f)grit+=smooth(2.f-37.f*size)*.55f*volume(local*32.f,175);
     if(size<.033f)grit+=smooth(2.f-61.f*size)*.46f*volume(local*54.f,998);
     V lightDir=E*(1-c.dawn)+V{0,c.az,1}*c.dawn;
     float micro=volume(local*6.27f,197)-volume(local*6.27f+lightDir*.46f,197);
     float inclusion=smooth((shard+.27f*grit-.37f)*6.f);
     V l={.87f*lightDir.x-.46f*lightDir.z+.2f*lightDir.y,.34f*lightDir.x+.90f*lightDir.y+.34f*lightDir.z,
          .36f*lightDir.x-.45f*lightDir.y+.82f*lightDir.z};
     float voids=vesicle(q*2.21f,.083f+.23f*wear,size*2.21f,l);
     float fleck=0;
     if(size<.048f)fleck=vesicle(local*7.3f,.19f+.28f*wear,size*7.3f,lightDir);
     float scale=.63f+.55f*wear;
     float flecks=volume(local*32.f,1871)*smooth(1.72f-size*28);
     float detail=1+scale*(.21f*grit+.23f*micro)+.082f*shard+.143f*inclusion+voids+fleck+.20f*flecks;
     float color=out.color.r*contact*clamp(detail,.26f,1.73f);
     out.color=rgb(color*(1-c.dawn),color*c.dawn,c.dawn);
   }
 }
}
