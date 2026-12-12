#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <vector>

constexpr float PI=3.14159265359f, TAU=2*PI;
using Color=unsigned;
enum Mat { Plain, Brass, Glass, Wood, Window, Lamp, Glow, Water, Paper, Ceramic, Leaf, Metal, Coffee, DarkWood, Dust };
// 颜色为 0xRRGGBB。Glass 是有色不透明亮漆，Window 夜间发出暖光，Lamp 由开关控制，Glow 常亮。
struct V{
    float x=0,y=0,z=0;
    constexpr V()=default;
    constexpr V(float x,float y,float z):x(x),y(y),z(z){}
    V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
    V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
    V operator-()const{return {-x,-y,-z};}
    V operator*(float s)const{return {x*s,y*s,z*s};}
    V operator/(float s)const{return *this*(1.f/s);}
};
inline V operator*(float s,V v){return v*s;}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(V a){return sqrtf(dot(a,a));}
inline V unit(V a){return a/std::max(1.e-9f,length(a));}
inline V ry(V a,float angle){float c=cosf(angle),s=sinf(angle);return {c*a.x+s*a.z,a.y,c*a.z-s*a.x};}
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float smooth(float a,float b,float v){float x=sat((v-a)/(b-a));return x*x*(3-2*x);}
struct State {
    float t=0;                         // 物理秒
    bool light=true,paused=false;
    float sun=1;                       // 灯光 0..1
    float water=0,wind=0,ant=0;         // 各事件强度 0..1
    float pourTime=99,windTime=99,antTime=99; // 激活时归零，之后计秒。倒水12秒，风9秒，蚁13秒
    float build=0;                     // 观测台建造 0..1，耗时 7 秒
    int discoveries=0;                 // 记录种类数量
    bool seen=false;                   // 望远镜锁定
    float cursor=0;
    V pointer,bug,eye;
    float walk[62]={},detour[62]={},gazeTime=99;
};
struct Vertex {V p,n;Color c;};
struct Mesh {
    std::vector<Vertex> v;
    void tri(V a,V b,V c,Color color,Mat mat=Plain);
    void quad(V a,V b,V c,V d,Color color,Mat mat=Plain);
    void box(V center,V size,Color color,Mat mat=Plain,float yaw=0); // size 是全长，yaw 与 ry 同向，弧度
    void beam(V a,V b,float width,float height,Color color,Mat mat=Plain); // 本地 Y 指向上
    void tube(V a,V b,float r0,float r1,Color color,Mat mat=Plain,int sides=12,bool caps=true);
    void rod(V a,V b,float r,Color color,Mat mat=Plain,int sides=10);
    void ball(V center,V radii,Color color,Mat mat=Plain,int sides=12,int rings=8);
    void torus(V center,V axis,float radius,float wire,Color color,Mat mat=Plain,int sides=32,int segments=8);
    void face(V a,V b,V c,V na,V nb,V nc,Color color,Mat mat);
};
