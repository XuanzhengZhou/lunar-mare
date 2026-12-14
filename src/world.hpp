#pragma once
#include <cmath>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <omp.h>
using namespace std;
#ifdef BASE
constexpr int W=8192,H=6144;
#else
constexpr int W=8192,H=8192;
#endif
constexpr int CX=W/2,CZ=H/2,N=W*H;
struct Surface{float y,limit,cold;uint32_t key;};
inline float sat(float a){return max(0.f,min(a,1.f));}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
inline float lerp1(float x,float y,float u){return x+(y-x)*u;}
inline uint32_t mix32(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
inline float hash1(uint32_t i,uint32_t j,uint32_t s=0){return float(mix32(i*47587821u+j*1299709u+s*972713u)>>8)*5.96046448e-8f;}
inline float field(float a,float b,int s){
 int i=floorf(a),j=floorf(b);float x=smooth(a-i),z=smooth(b-j);
 return lerp1(lerp1(hash1(i,j,s),hash1(i+1,j,s),x),lerp1(hash1(i,j+1,s),hash1(i+1,j+1,s),x),z)*2-1;
}
