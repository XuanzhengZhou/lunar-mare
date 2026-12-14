#pragma once
#include "world.hpp"
#include <random>

// Small simple craters over the existing mare. NAC M1104423389L (fading
// bright ejecta) and M110771566R (oblique wings) are morphology references.
// Radii are heightfield cells. Order matters when a young crater cuts an old rim.
inline void impacts(vector<float>& h, vector<float>& mat) {
    mt19937 gen(984231);
    auto rnd=[&](){return generate_canonical<float,24>(gen);};
    for(int age=0;age<4;age++){
        int counts[]={20400,12500,6500,2500};
        for(int n=0;n<counts[age];n++){
            float X=W*rnd(), Z=H*rnd();
            // Truncated cumulative size relation N(>R) ~ R^-2.
            float R=2.45f/sqrtf(.004f+.996f*rnd());
            float fresh=(age+rnd())*.25f;
            float angle=6.283185f*rnd(), c=cosf(angle), s=sinf(angle);
            bool oblique=rnd()<.073f;
            float stretch=1.f+rnd()*(oblique?.23f:.067f);
            float reach=1.95f+2.8f*smooth((fresh-.62f)*3.f)*smooth((R-5.f)*.12f);
            float depth=(.052f+.26f*fresh)*(.75f+.29f*rnd());
            float width=.33f-.19f*fresh;
            int seed=age*250000+n;
            int e=int(ceilf(R*reach*stretch))+1;
            for(int z=max(0,int(Z)-e);z<=min(H-1,int(Z)+e);z++){
                for(int x=max(0,int(X)-e);x<=min(W-1,int(X)+e);x++){
                    float a=(x-X)/R,b=(z-Z)/R;
                    float u=(a*c+b*s)/stretch,v=b*c-a*s;
                    float q=sqrtf(u*u+v*v);
                    if(q>=reach)continue;
                    float inv=1.f/max(.28f,q),i=u*inv,j=v*inv;
                    float fault=field(i*3.f,j*3.f,seed);
                    float rough=field(7.f*u,7.f*v,seed+29);
                    float r=q+smooth((q-.28f)*1.7f)*(.067f*fault+.024f*rough);
                    float bowl=sat(1.f-r*r);
                    float rim=smooth(1.f-abs(r-1.f)/width);
                    float wing=oblique?.16f+1.38f*j*j:1.f+.26f*i;
                    float lobe=wing*(1.f+.41f*fault+.18f*rough);
                    float outer=smooth((reach-q)/(.38f*reach))*smooth((r-.69f)*3.6f);
                    float ray=0;
                    if(outer>0 && R>5.f){
                        float t=field(17.f*i+.38f*rough,17.f*j,seed+57);
                        ray=smooth((t-.14f)*2.2f);
                    }
                    float blanket=outer*lobe/max(1.f,r*r);
                    int k=z*W+x;
                    h[k]+=R*depth*(-bowl*(1.f-(1.f-fresh)*.52f*(1.f-bowl))
                        +.137f*rim*lobe+.074f*blanket*(1.f+ray));
                    mat[k]*=1.f+fresh*fresh*(.05f*bowl+.125f*rim*lobe
                        +outer*lobe*(.106f+.32f*ray)/max(1.f,r));
                }
            }
        }
    }
}
