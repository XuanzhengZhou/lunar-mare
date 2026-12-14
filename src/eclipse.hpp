// Clip each vertical slice of the solar disc at the true mesh silhouette.
static void eclipse(const Frame& c){
 if(c.time<18546)return;
 V o{c.x,c.y,c.z};
 // Project the actual displaced mesh edges onto the solar pupil.
 for(auto &m:chunks){
   int R=m.res;
   auto edge=[&](V a,V b){
     if(a.x>b.x)swap(a,b);
     int L=max(0,int((a.x/ALPHA+1)*rays*.5f-1));
     int H=min(rays-1,int((b.x/ALPHA+1)*rays*.5f+1));
     for(int t=L;t<=H;t++){
       float x=ray[t].x;
       if(x<a.x||x>b.x||b.x-a.x<1e-10f)continue;
       ray[t].bottom=max(ray[t].bottom,lerp1(a.y,b.y,(x-a.x)/(b.x-a.x)));
     }
   };
   auto proj=[&](int k){V a=m.vertices[k].p-o;return a*(1/a.z);};
   for(int face=0;face<6;face++)for(int i=0;i<R;i++)for(int j=0;j<R;j++){
     int k=(face*(R+1)+i)*(R+1)+j;
     V a=proj(k);if(abs(a.x)>.048f||a.y<c.az-.045f)continue;
     V b=proj(k+1),d=proj(k+R+1),e=proj(k+R+2);
     edge(a,b);edge(a,d);edge(b,d);edge(b,e);edge(d,e);
   }
 }
 for(auto& b:blocks){
   if(hero(b))continue;
   V delta=b.p-o;
   if(delta.z<=0||abs(delta.x)>1.7f*b.r+.005f*delta.z||abs(delta.y-c.az*delta.z)>1.8f*b.r+.005f*delta.z)continue;
   for(auto& r:ray){
     auto hits=[&](float y){
       V n;float d;
       return b.hit(o,V{r.x,y,1},d,n);
     };
     float hi=c.az+r.top,lo=c.az-r.top;
     if(hits(hi)){r.bottom=hi+.01f;continue;}
     if(!hits(lo))continue;
     for(int j=0;j<11;j++){
       float mid=(lo+hi)*.5f;
       if(hits(mid))lo=mid;else hi=mid;
     }
     r.bottom=max(r.bottom,hi);
   }
 }
}
