#pragma once
#include "geo.hpp"
struct Section { float height,ledge,talus,fade; };
inline Section channel(float x,float z){
 float fade=smooth((z+2890)/600)*smooth((1650-z)/400);
 if(fade<=0||abs(x)>770)return {};
 float mid=river(z), bend=(river(z+30)-river(z-30))/60;
 float k=field(x/380,z/440,14),w=field(x/126,z/164,989);
 float width=(340+20*sinf(z/179)+13*k+15*field(x/245,z/338,641))*sqrtf(1+.79f*bend*bend);
 float off=x-mid+11*w+3.2f*field(x/42,z/51,847);
 float q=abs(off)/width;
 if(q>1.4f)return {};
 float scars=field(.014f*x,.011f*z,765);
 float talusFan=smooth(.44f+.79f*scars+.28f*field(x/27,z/41,544));
 float toe=.042f+.019f*k+.021f*talusFan;
 float crown=1+.027f*scars+.015f*field(x/46,z/29,428);
 float slope=sat((q-toe)/(crown-toe));
 // Wider apron at the bottom without changing rim and floor elevations.
 slope-=.057f*slope*(1-slope);
 float a=.117f, v=slope<a?.5f*slope*slope/a:slope>1-a?1-a-.5f*(1-slope)*(1-slope)/a:slope-.5f*a;
 float f=v/(1-a);
 float toeMask=smooth(q*7)*smooth((.92f-slope)*3);
 float depth=fade*(145+8*k+5*sinf(z/148));
 float rock=smooth(.55f+.77f*field(x/113,z/128,125)+.26f*scars);
 float belt=smooth((f-.802f)*15)*smooth((1-f)*26);
 float strat=field(x/94,z/79,233)+.29f*field(x/25,z/23,762);
 // Intermittent massive unit and thinner, broken cap near the rim.
 float layer=depth*(f-1)+strat*2.1f;
 float seams=field(x/34,z/47,173);
 float fault=field(x/13,z/19,643);
 auto lip=[&](float t,float span){
   return smooth(t/span+.5f)-smooth(t/15.f+.5f);
 };
 float shelf=lip(layer+14+3*scars+fault,3.4f)*smooth(.7f+.87f*seams)
            +.63f*lip(layer+6.4f+2*scars,2.3f)*smooth(.48f-.91f*seams+.41f*fault);
 float face=field(x/9,z/12,482)+.48f*field(x/4,z/4,325);
 float apron=toeMask*(talusFan*(5.6f+1.25f*face)+.68f*face+1.62f*field(x/35,z/41,44));
 float ledge=belt*rock;
 float buried=smooth(.61f-1.02f*seams+.23f*face);
 float beds=ledge*(4.25f*shelf+1.54f*face+1.05f*strat+.54f*fault)*(1-.68f*buried);
 float rubble=toeMask*(.39f+.6f*talusFan)+.55f*belt*buried;
 return {depth*(f-1)+fade*(apron+beds),fade*ledge,fade*rubble,fade};
}
