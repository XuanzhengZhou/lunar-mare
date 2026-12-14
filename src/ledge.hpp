#pragma once
#include "channel.hpp"

// Two metres per cell. Apollo 15 Mission Report, section 9.8.2
// describes discontinuous exposures in the upper ~15% of the rille wall.
// The small-scale joint pattern and individual rock groups are synthetic.
inline void outcrops(vector<float>& h, vector<float>& al){
    constexpr int X=780,Z0=-2820,Z1=1380,stride=2*X;
    struct Relief {float dh=0, tint=0, stone=0, rockTint=0;};
    vector<Relief> delta(stride*(Z1-Z0));
    auto at=[&](int x,int z)->Relief& {return delta[(z-Z0)*stride+X+x];};
    auto mask=[](float x,float z){
        // Keep both limbs of Earth clear over the far shoulder. The long lens
        // follows this corridor until the camera rises out of the valley.
        float across=abs(x-(91.f+.33116f*(z+1600)));
        float occult=smooth((z+1700)/75)*smooth((-1000-z)/135)*
                     smooth((125-across)/80);
        float ends=smooth((z-Z0)/420.f)*smooth((Z1-z)/260.f);
        return ends*(1-occult);
    };
    #pragma omp parallel for schedule(static)
    for(int z=Z0;z<Z1;z++)for(int x=-X;x<X;x++){
        auto m=channel(x,z);
        if(m.ledge<=0)continue;
        float fracture=field(x*.066f,z*.070f,4550);
        float patch=field(x*.011f,z*.014f,4551);
        float shard=field(x*.24f,z*.24f,4552);
        // Broken, locally subhorizontal units. Avoid making the ledges
        // follow a fixed distance from the valley centreline.
        float depth=-m.height/max(m.fade,.01f)+1.9f*patch+.57f*fracture;
        float high=smooth((depth-1.1f)/3.f)*smooth((12.8f-depth)/4.f);
        float low=smooth((depth-13.f)/3.3f)*smooth((23.f-depth)/3.4f);
        float cover=field(x*.032f,z*.023f,4553);
        float exposed=m.ledge*(high*smooth(.72f+.85f*patch+.47f*cover)
                             +low*smooth(.39f+.81f*cover-.27f*patch));
        if(exposed<=0)continue;
        // Two families of non-periodic joints. Shared coordinates carry
        // the same fracture across adjacent beds, with occasional infill.
        float a=.46f*x+.89f*z+2.9f*fracture;
        float b=.89f*x-.46f*z+2.3f*cover;
        float jointA=field(a*.109f,b*.027f,4554)+.062f*shard;
        float jointB=field(b*.079f,a*.019f,4555)+.061f*fracture;
        float seam=max(smooth(1-abs(jointA)*5.1f),
                       smooth(1-abs(jointB)*6.5f)*smooth(.53f+.85f*patch));
        float step=smooth(.5f+jointA*4)-.5f;
        float cap=smooth((9.5f-depth)*.76f+.42f*fracture)-.5f;
        auto& d=at(x,z);
        d.dh=exposed*(.64f*step+.56f*cap+.22f*shard+.24f*fracture-.73f*seam);
        d.tint=exposed*(.055f+.047f*step+.055f*shard-.21f*seam);
    }

    // Rockfall sources are isolated patches, each feeding a short fan.
    // Rasterize shallow truncated slabs into a max envelope so overlapping
    // fragments do not add up to spires. Independent seeds leave the outer
    // terrain generator's random sequence untouched.
    for(int id=0;id<4200;id++){
        unsigned seed=0;
        auto rnd=[&](){return hash1(id,seed++,4577);};
        float z=Z0+70+(Z1-Z0-140)*rnd();
        float side=rnd()<.5f?-1.f:1.f;
        float bend=(river(z+28)-river(z-28))/56;
        float inv=1/sqrtf(1+bend*bend);
        float x=river(z)+side*(300+56*rnd())/inv;
        auto source=channel(x,z);
        float cracks=field(x*.017f,z*.019f,4539);
        if(rnd()>(.21f+.75f*source.ledge)*smooth(.55f+cracks))continue;
        int count=5+int(16*rnd());
        float reach=22+282*powf(rnd(),1.25f);
        float bias=23*(rnd()-.5f),size=.84f+.32f*rnd();
        for(int k=0;k<count;k++){
            float run=k<3?rnd()*25:reach*sqrtf(rnd());
            float lateral=(rnd()+rnd()-1)*(17+.15f*run)+bias*run/300;
            float cx=x+inv*(-side*run+bend*lateral);
            float cz=z+inv*(side*bend*run+lateral);
            if(abs(cx)>=X-10||cz<Z0+10||cz>=Z1-10)continue;
            auto c=channel(cx,cz);
            if(c.fade<.28f||c.talus+.9f*c.ledge<.09f)continue;
            float off=abs(cx-river(cz));
            // Stop before reaching the floor. Small fractions of long
            // runs survive close to the toe as scattered buried slabs.
            float wt=smooth((off-32)/40)*c.fade;
            if(wt<=0||rnd()>.29f+.72f*c.ledge+.59f*c.talus)continue;
            float radius=min(5.7f,size*(1.06f+(k==0?3.9f:2.75f)*powf(rnd(),3.2f)));
            float angle=atan2f(1,bend)+.88f*(rnd()-.5f)+.003f*run*(rnd()-.5f);
            float co=cosf(angle),si=sinf(angle);
            float ratio=.54f+.36f*rnd(),top=.21f+.26f*rnd();
            float uTilt=.29f*(rnd()-.5f),vTilt=.21f*(rnd()-.5f);
            float tint=.32f*rnd()-.13f;
            int extent=int(ceilf(1.33f*radius));
            for(int j=int(cz)-extent;j<=int(cz)+extent;j++)
            for(int i=int(cx)-extent;i<=int(cx)+extent;i++){
                float u=(co*(i-cx)+si*(j-cz))/radius;
                float v=(co*(j-cz)-si*(i-cx))/radius;
                float edge=min({1.f-abs(u)-.22f*abs(v),ratio-abs(v)-.13f*abs(u),
                                .87f-.68f*u+.66f*v,.84f+.72f*u-.6f*v});
                if(edge<=0)continue;
                float roof=top+uTilt*u+vTilt*v+.053f*field(i*.42f,j*.42f,4589);
                float stone=wt*radius*min({edge*1.06f,roof,.48f-.27f*v});
                auto& d=at(i,j);
                if(stone>d.stone){
                    d.stone=stone;
                    d.rockTint=tint*wt*smooth(4*edge);
                }
            }
        }
    }
    #pragma omp parallel for schedule(static)
    for(int z=Z0;z<Z1;z++)for(int x=-X;x<X;x++){
        const auto& d=at(x,z);
        float wt=mask(x,z);
        int idx=(z+CZ)*W+x+CX;
        h[idx]+=wt*clamp(d.dh+d.stone,-1.42f,2.38f);
        al[idx]*=1+wt*(d.tint+d.rockTint);
    }
}
