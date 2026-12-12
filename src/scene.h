#pragma once
#include "mesh.h"
#include "play.h"
#include "props.h"
#include "weather.h"
namespace desk {
constexpr V Y{0,1,0};
inline void stage(Mesh&m){
    m.box({0,-.53f,0},{90,1.06f,70},0xb57d45,Wood);
    // 远处的一圈藏书架为低机位提供散焦背景，留出北窗。
    constexpr Color books[]={0x44322c,0x22454b,0x845038,0x623128,0x30483e,0xa68159,0x2c3844};
    for(int wall=0;wall<4;wall++){
        float yaw=wall*PI*.5f;
        auto block=[&](V center,V size,Color color,Mat mat=Plain){
            m.box(ry(center,yaw),size,color,mat,yaw);
        };
        block({0,12,-19.9f},{41,26,.4f},0x281921);
        for(int shelf=0;shelf<4;shelf++){
            float y=4.6f*shelf;
            block({0,y,-17.92f},{38,.32f,3.2f},0x392218,DarkWood);
            for(int j=0;j<54;j++){
                if(!wall && j>=32&&j<45)continue;
                int k=j+67*shelf+242*wall;
                float x=(j-26.5f)*.685f,h=2.5f+life::random01(k)*1.78f,z=-18.08f+life::random01(k+237)*.55f;
                block({x,y+h*.5f,z},{.643f,h,2.04f},books[(k*31+shelf)%7]);
                for(float band:{.21f,.85f})
                    block({x,y+h*band,z+1.025f},{.61f,.075f,.027f},0xae7b36,Brass);
            }
        }
        for(int j=0;j<=6;j++)block({(j-3)*6.165f,8,-16.85f},{.27f,18,.96f},0x392219,DarkWood);
    }
    for(int k=0;k<3;k++)for(int i=0;i<4;i++)
        m.box({4.30f+2.74f*k,2.6f+i*4.6f,-18.9f},{2.48f,4.2f,.09f},0x6096a8,Glass);
    props(m);town(m);
}
inline void river(Mesh&m,const State&s){
    float h=.105f+.525f*s.water;
    for(int i=0;i<144;i++){
        auto edge=[&](int j){float a=TAU*j/144;return V{6.276f*cosf(a),h,3.883f*sinf(a)};};
        V a=edge(i),b=edge(i+1);
        m.tri({0,h,0},b,a,0x249da4,Water);
        m.quad(a,b,b-Y*(h-.015f),a-Y*(h-.015f),0x249da4,Water);
    }
}
inline void live(Mesh&m,State&s){
    m.v.clear();animateProps(m,s);animateTown(m,s);river(m,s);
    life::people(&m,s);life::ant(m,s);life::observatory(m,s);life::weather(m,s);
}
}
