#pragma once
#include "world.hpp"
constexpr int F=24,LX=1000,FZ=-3860,EX=3100,FU=LX*2*F,FV=(EX-FZ)*F;
struct Fine{float y,cold,slope,horizon;};
// Preserve height in FP32; only radiometric terms are quantised.
struct Packed{float y;uint16_t cold;int8_t slope,horizon;};
static_assert(sizeof(Packed)==8);
static Packed *detailMap;
inline float edgeWeight(float x,float z){
 return smooth((LX-abs(x))/148)*smooth((z-FZ)/120)*smooth((EX-z)/180);
}
