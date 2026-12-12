#pragma once
#include "life.h"
namespace life {
inline void weather(Mesh&m,const State&s){
    float t=s.t;
    // 黄铜长嘴壶从画外探入，重力射流平滑扫进河道。
    float age=s.pourTime;
    if(age<6.25f){
        float appear=envelope(age,0,1,4.68f,6.25f);
        V mouth={4.14f+(1-appear)*8,3.92f+(1-appear)*5,1.75f};
        V previous=mouth;
        float rad=.166f;
        for(int j=1;j<=22;j++){
            float f=j/22.f;
            V next=mouth+V{6.7f*f,2.9f*f-2.54f*sinf(f*PI*.93f),-.39f*f};
            float radius=.15f+.35f*f*f;
            m.tube(previous,next,rad,radius,0xc89646,Brass,24,false);
            previous=next;rad=radius;
        }
        V direction=unit(V{1,-.67f,-.06f});
        m.torus(mouth,direction,.17f,.034f,0xe8bc64,Brass);
        m.rod(mouth,mouth+direction*.02f,.151f,0x312331,Metal,24);
        V last=mouth;
        float old=0;
        for(int j=0;j<=28;++j){
            float f=j/28.f, a=age-f*.36f;
            float w=envelope(a,.92f,1.28f,4.12f,4.51f);
            V q=mouth+V{-.725f*f,(.105f+.525f*s.water-mouth.y)*f*f,.011f*sinf(f*32-t*22)};
            float r=w*(.133f-.063f*f+.009f*sinf(t*20-f*28));
            if(j&&r>0&&old>0)m.tube(last,q,old,r,0xa2ecf6,Water,12,false);
            old=r;last=q;
        }
        if(old>.01f){
            for(int j=0;j<42;j++){
                float a=j*2.4f,f=fmodf(t*2.24f+random01(j),1.f),r=.56f*f;
                V p=last+V{r*cosf(a),1.75f*f*(1-f)*random01(j+99),r*sinf(a)};
                m.ball(p,{.021f,.031f,.021f},0xb6f5ef,Glow,5,3);
            }
        }
    }
    // 枯叶的平移、涡旋、翻滚共同表现气流。
    if(s.wind>.01f){
        for(int j=0;j<150;j++){
            float a=random01(2*j)*TAU+t*(2+random01(j));
            float f=fmodf(random01(j)+s.windTime*.56f,1.f);
            float rad=.48f+1.1f*random01(j+82);
            V p{-8+16*f,1.84f+rad*sinf(a),rad*cosf(a)+5.7f*(random01(j+15)-.5f)};
            V u=ry(V{.113f,.064f*sinf(3*a),0},a)*s.wind;
            V v=ry(V{0,.048f*cosf(a),.045f},a)*s.wind;
            Color cloth=j%3==0?0xe3a538:(j%3==1?0xffeac0:0x777734);
            m.quad(p-u,p+v,p+u,p-v,cloth,Paper);
        }
        for(int j=0;j<14;j++){
            float f=fmodf(random01(j)+s.windTime*.54f,1.f);
            auto loc=[&](float u){
                return V{-9+18*u,1.52f+.88f*sinf(u*6+j*3.1f+t),3.8f*cosf(u*3+j*2.f)+.35f*sinf(19*u+t)};
            };
            for(int i=0;i<16;++i){
                float a=f-i*.007f,b=a-.007f;
                V y=up*(.012f*sinf(PI*i/16.f)*s.wind);
                m.quad(loc(a)-y,loc(a)+y,loc(b)+y,loc(b)-y,0xf0efde,Glow);
            }
        }
    }
    for(int j=0;j<98;j++){
        float x=random01(j+776)*16.f-8.f,y=random01(j+865)*4.7f+.14f;
        V p{x+.43f*sinf(t*.35f+j),y+.24f*sinf(t*.51f+j*2),random01(j+8)*10-5.f};
        float r=.012f*smooth(.1f,.85f,sinf(j*32.f+t));
        if(r>.002f)m.ball(p,{r,r,r},0xffd083,Dust,4,2);
    }
}
}
