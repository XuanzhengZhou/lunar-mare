#pragma once
#include "measured.hpp"
namespace horizon {
constexpr int step=16,nx=4097,nz=1601;
static vector<Surface> grid;
inline void build(){
 survey::load();grid.resize(nx*nz);
 #pragma omp parallel for
 for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){
   float x=(i-nx/2)*step,z=j*step-CZ;
   grid[j*nx+i].y=survey::surface(x,z);
 }
 #pragma omp parallel for
 for(int i=0;i<nx;i++){
   int hull[nz],len=0;
   for(int j=nz-1;j>=0;j--){
     int k=j*nx+i;
     auto& v=grid[k];
     float y=v.y;
     while(len>1&&(grid[hull[len-1]*nx+i].y-y)*(hull[len-2]-j)<=(grid[hull[len-2]*nx+i].y-y)*(hull[len-1]-j))len--;
     v.limit=len?(grid[hull[len-1]*nx+i].y-y)/((hull[len-1]-j)*step):0;
     hull[len++]=j;
     float dx=(grid[k+(i<nx-1)].y-grid[k-(i>0)].y)/(2*step);
     float dz=(grid[k+nx*(j<nz-1)].y-grid[k-nx*(j>0)].y)/(2*step);
     float al=.91f+.05f*field(i*.13f,j*.13f,141)+.04f*field(i*.57f,j*.57f,965);
     float norm=1/sqrtf(1+dx*dx+dz*dz);
     v.cold=al*(.042f+.33f*sqrtf(sat((E.y-E.x*dx-E.z*dz)*norm)));
     v.key=(unsigned(clamp(int((dz+4)*8192),0,65535))<<16)|clamp(int(24000*al*sqrtf(norm)),0,65535);
   }
 }
}
inline float sample(float x,int j){
 float u=clamp(x/step+nx/2,0.f,nx-1.001f);
 auto a=grid.data()+j*nx+int(u);
 return lerp1(a->y,a[1].y,u-int(u));
}
}
