#pragma once
#include "city.h"
namespace life {
constexpr V up{0,1,0};
inline float random01(int id){return canal::rand01(id+113);}
inline void people(Mesh* target,State& s,float dt=0){
    constexpr Color coat[]={0xb7392b,0x1c5967,0xffbe36,0x2b3637,0x358670,0xe6e0bd,0x812742};
    float level=.105f+.525f*s.water;
    for(int i=0;i<62;i++){
        int lane=i%5;
        float a=random01(i+9),b=random01(i+183);
        bool along=lane<3;
        float r=along?4.24f:2.1f;
        float speed=(.31f+.19f*a);
        float u=s.walk[i]+(i+.21f*b)*1.08f;
        float step=fmodf(u,4*r);
        float value=r-fabsf(2*r-step);
        float sign=step<2*r?1.f:-1.f;
        auto route=[&](float v){
            if(lane<2)return V{v,.326f,cityRiver(v)+(lane==1?-.71f:.69f)+(b-.5f)*.123f};
            if(lane==2)return V{v,.326f,-1.12f+(b-.5f)*.20f};
            return V{(lane==3?-2.35f:2.2f)+(b-.5f)*.17f,.326f,v+.37f};
        };
        V p=route(value);
        float alarm=s.ant*(1-smooth(.85f,2.9f,length(s.bug-p)));
        float delta=along?p.x-s.bug.x:p.z-s.bug.z;
        float offset=alarm*.74f*delta/sqrtf(delta*delta+.16f);
        if(!target)s.detour[i]+=std::clamp(offset-s.detour[i],-1.25f*dt,1.25f*dt);
        value=std::clamp(value+s.detour[i],-r,r);
        p=route(value);
        if(alarm>.1f)sign=delta<0?-1.f:1.f;
        V dir=unit(route(value+.01f*sign)-p);
        float watch=s.cursor*(1-smooth(1.0f,2.45f,length(s.pointer-p)))*(1-alarm);
        if(s.seen)watch=std::max(watch,.86f*(1-smooth(2.f,3.6f,s.gazeTime)));
        if(!target){
            float pace=alarm>.12f?2.9f:(watch>.3f||level>.31f?0.f:1.f);
            s.walk[i]+=dt*speed*pace;
            continue;
        }
        Mesh& m=*target;
        if(watch>.2f)dir=unit(V{s.eye.x-p.x,0,s.eye.z-p.z});
        V right=cross(up,dir);
        float w=.91f+a*.22f;
        float tread=sinf(u*29+i)*(1-watch);
        bool afloat=level>.31f;
        if(afloat){
            p.y=level+.026f+.007f*sinf(i+s.t*3);
            m.torus(p,up,.065f,.021f,0xf97926,Plain,10,4);
        }
        p.y+=.006f*fabsf(tread);
        V shoulder=p+up*(.105f*w),hip=p+up*(.061f*w);
        V head=shoulder+up*(.039f*w)+dir*(watch*.009f);
        m.tube(hip,shoulder,.027f,.022f,coat[i%7],Plain,6);
        m.ball(head,{.025f,.029f,.026f},0xeaa470,Plain,6,4);
        V hair=head+up*(.016f+.006f*watch)-dir*(.006f+watch*.009f);
        m.ball(hair,{.028f,.020f,.027f},i%4==1?0x955c2b:0x35222a,Plain,6,4);
        if(i%3==0)m.rod(hair,hair+up*.009f,.036f,0xfed583,Plain,7);
        for(int side:{-1,1}){
            V foot=p+right*(side*.013f)+dir*(.022f*side*tread);
            foot.y+=.008f*std::max(0.f,side*cosf(u*29+i));
            if(!afloat)m.rod(hip+right*(side*.012f),foot,.0095f,0x242633,Plain,4);
            V arm=shoulder+right*(side*.024f);
            float raise=std::max(watch,alarm);
            V hand=arm+dir*(side*.023f*tread*(1-raise)+.028f*raise)+right*(side*(.009f+.023f*raise))
                +up*(-.043f+.078f*raise);
            m.rod(arm,hand,.0095f,coat[i%7],Plain,4);
            if(raise>.3f)m.ball(hand,{.011f,.011f,.011f},0xffbf83,Plain,5,3);
        }
    }
}
inline void ant(Mesh&m,const State&s){
    if(s.ant<=.001f)return;
    float t=s.antTime;
    float scale=.74f*s.ant;
    V c=s.bug+up*(.28f*scale+.025f*sinf(t*19));
    float floor=std::max(s.bug.y,.63f*s.water*(1-smooth(4.1f,5.2f,fabsf(s.bug.x))));
    c.y=std::max(c.y,floor+.222f*scale);
    auto p=[&](float x,float y,float z){return c+ry({x,y,z},-.21f*cosf(s.bug.x*.95f+.25f))*scale;};
    constexpr Color chitin=0x50201b,dark=0x29151a;
    m.ball(p(-.51f,.082f,0),V{.404f,.277f,.262f}*scale,dark,Ceramic,24,14);
    m.ball(p(-.165f,.038f,0),V{.136f,.101f,.101f}*scale,chitin,Ceramic);
    m.ball(p(.095f,0,0),V{.223f,.175f,.165f}*scale,0x7e2d19,Ceramic,20,12);
    m.ball(p(.39f,.025f,0),V{.213f,.183f,.202f}*scale,chitin,Ceramic,24,14);
    for(int side:{-1,1}){
        m.ball(p(.466f,.086f,.165f*side),V{.058f,.057f,.043f}*scale,0x101820,Glass);
        V tip=p(.504f,.119f,.071f*side);
        for(int k=1;k<=6;k++){
            float f=k/6.f;V next=p(.504f+.51f*f,.119f+.39f*sinf(2.3f*f)+.056f*f*sinf(t*9+side),
                side*(.071f+.34f*f+.09f*f*sinf(t*4)));
            m.rod(tip,next,.015f*scale,dark,Plain,6);tip=next;
        }
        m.ball(tip,V{.045f,.019f,.028f}*scale,chitin,Ceramic);
        for(int j=-1;j<=1;j++){
            float phase=t*13+side*PI*.5f+j*PI;
            float stride=cosf(phase)*.142f;
            V a=p(.04f+j*.09f,-.025f,.122f*side);
            V knee=p(.04f+j*.32f+stride*.43f,.095f+.035f*sinf(phase),side*.426f);
            V foot=p(.05f+j*.47f+stride,-.25f,side*.63f);
            foot.y=floor+.112f*std::max(0.f,sinf(phase));
            m.tube(a,knee,.040f*scale,.03f*scale,chitin,Ceramic,8);
            m.tube(knee,foot,.03f*scale,.014f*scale,dark,Plain,8);
            m.rod(foot,foot+V{.072f,.003f,0}*scale,.015f*scale,dark,Plain,6);
        }
    }
}
inline void observatory(Mesh&m,const State&s){
    float t=s.t,k=s.build;
    Color gold=0xe9ad45,teal=0x135058,iron=0x293039;
    V p{0,.329f,0};
    auto disc=[&](float h,float r,float r1,float thick,Color c,Mat mat){
        m.tube(p+up*h,p+up*(h+thick),r,r1,c,mat,48);
    };
    disc(0,.82f,.80f,.048f,teal,Metal);
    disc(.048f,.785f,.765f,.021f,gold,Brass);
    disc(.069f,.729f,.723f,.017f,0x15373f,Ceramic);
    for(int j=0;j<24;j++){
        V arm=ry({.692f,0,0},TAU*j/24);
        m.beam(p+arm+up*.091f,p+arm*(j%3?.91f:.81f)+up*.091f,.022f,.008f,gold,Brass);
    }
    float lift=smooth(0,.58f,k);
    disc(.087f,.413f,.392f,.04f,gold,Brass);
    float h=.13f+lift*.97f;
    disc(.122f,.343f,.251f,h-.12f,teal,Metal);
    disc(h,.378f,.382f,.054f,gold,Brass);
    disc(h+.054f,.352f,.35f,.074f,iron,Metal);
    for(int i=0;i<10;i++){
        V d=ry({1,0,0},i*TAU/10);
        m.rod(p+up*.131f+d*.34f,p+up*h+d*.256f,.023f,gold,Brass);
    }
    if(k<=.01f){
        m.torus(p+up*.27f,up,.235f,.012f,0x51fddc,Glow,36,5);
        return;
    }
    float a=smooth(.30f,.69f,k),grow=smooth(.45f,.91f,k);
    float turn=1-smooth(.76f,1,k);
    V pivot=p+up*(h+.14f+.57f*a);
    V look=unit(s.eye-pivot);
    V aim=ry({0,.16f,1},t*.65f);
    V dir=unit(look*(1-turn)+aim*turn);
    V side=unit(cross(up,dir)),u=cross(dir,side);
    for(int j:{-1,1}){
        V base=p+up*(h+.10f)+side*(.265f*j);
        V mount=pivot+side*(.32f*j);
        m.beam(base,mount,.112f,.14f,gold,Brass);
        m.rod(mount,mount+side*(j*.091f),.128f,teal,Metal,20);
        m.rod(mount,mount+side*(j*.104f),.074f,gold,Brass,16);
    }
    if(grow<.01f)return;
    auto seg=[&](float x,float y,float r,Color c,Mat mat=Brass){
        m.rod(pivot+dir*(x*grow),pivot+dir*(y*grow),r*grow,c,mat,40);
    };
    seg(-.78f,.14f,.195f,0x995323);seg(-.53f,.03f,.223f,teal,Metal);
    seg(-.91f,-.76f,.091f,iron,Metal);seg(.02f,.83f,.244f,0xbd7827);
    seg(.12f,.70f,.254f,teal,Metal);seg(.67f,1.04f,.315f,0xefbb62);
    seg(.73f,.97f,.32f,iron,Metal);seg(1.04f,1.052f,.282f,0x073543,Glass);
    for(float x:{-.77f,-.53f,.1f,.57f,.71f,.97f})
        m.torus(pivot+dir*(x*grow),dir,(x<0?.212f:x<.6f?.25f:.33f)*grow,.021f*grow,gold,Brass,32,6);
    V end=pivot+dir*(1.06f*grow);
    m.torus(end,dir,.251f*grow,.013f*grow,s.seen?0x66e7ef:gold,s.seen?Glow:Brass,48,6);
    seg(1.053f,1.067f,.214f,s.seen?0x158ca4:0x0b576a,Glass);
    seg(1.067f,1.074f,.122f,0x04181e,Glass);
    V reflection=end+(u*.095f-side*.094f+dir*.024f)*grow;
    m.ball(reflection,V{.043f,.043f,.043f}*grow,0xfff5d9,Glow);
    if(s.seen)m.ball(end+dir*.027f,{.032f,.032f,.032f},0x5effef,Glow);
    for(int j=0;j<6;++j){
        V off=(u*cosf(j*TAU/6)+side*sinf(j*TAU/6))*.26f;
        m.rod(pivot+(off+dir*.15f)*grow,pivot+(off+dir*.67f)*grow,.013f*grow,gold,Brass,6);
    }
}
}
