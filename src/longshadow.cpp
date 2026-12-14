#include "geo.hpp"
#include "horizon.hpp"
#include <cstdio>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
// Bake the occlusion contributed by the distant DEM into the local shadow limit.
// Only use this on the V18-owned surface, never a link to an older version.
int main(){
 horizon::build();
 int fd=open("build/mare.bin",O_RDWR|O_NOFOLLOW);if(fd<0)return 2;
 auto m=(Surface*)mmap(nullptr,sizeof(Surface)*N,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
 if(m==MAP_FAILED)return 3;
 #pragma omp parallel for
 for(int x=0;x<W;x++){
   int len=0;int pos[horizon::nz];float hs[horizon::nz];
   for(int j=horizon::nz-1;j>=H/horizon::step;j--){
     int z=j*horizon::step;
     float y=horizon::sample(x-CX,j);
     while(len>1&&(hs[len-1]-y)*(pos[len-2]-z)<=(hs[len-2]-y)*(pos[len-1]-z))len--;
     hs[len]=y;pos[len++]=z;
   }
   for(int z=0;z<H;z++){
     auto& v=m[z*W+x];
     int lo=0,hi=len-1;
     while(lo<hi){
       int k=(lo+hi)/2;
       if((hs[k]-v.y)*(pos[k+1]-z)>(hs[k+1]-v.y)*(pos[k]-z))hi=k;else lo=k+1;
     }
     v.limit=max(v.limit,(hs[lo]-v.y)/(pos[lo]-z));
   }
 }
 return msync(m,N*sizeof(Surface),MS_SYNC);
}
