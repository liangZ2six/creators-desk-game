#pragma once
#include "life.h"
struct Camera {
    V at{0,.76f,0}, eye,x,y,z;
    float yaw=.10f, elevation=.55f, range=23.2f, aspect=1.77778f;
    float focal=3.62f;
    void update(float a){
        aspect=a;
        focal=3.62f*std::min(1.f,aspect/1.55f);
        eye=at+ry({0,range*sinf(elevation),range*cosf(elevation)},yaw);
        z=unit(at-eye);x=unit(cross(z,{0,1,0}));y=cross(x,z);
    }
    V project(V p)const{
        V d=p-eye;float z1=dot(d,z);
        return {.5f+.5f*dot(d,x)*focal/aspect/z1,.5f-.5f*dot(d,y)*focal/z1,z1};
    }
    V ground(float u,float v)const{
        V ray=z+x*((u*2-1)*aspect/focal)+y*((1-2*v)/focal);
        return eye+ray*((.325f-eye.y)/std::min(-.01f,ray.y));
    }
};
inline float mixf(float a,float b,float f){return a+(b-a)*f;}
inline float envelope(float t,float a,float b,float c,float d){return smooth(a,b,t)*(1-smooth(c,d,t));}
constexpr float demoDuration=48.f;
struct Play {
    State s; Camera cam;
    float zoom=23.2f,hover=0,lastMove=-99,ripple=5,scan=0;
    unsigned memory=0;
    int last=0,demoStep=0;
    bool demo=false,muted=false,hide=false,help=false;
    float messageAge=99;
    void reset(bool autoShow=false){
        bool silent=muted;
        *this=Play{};muted=silent;demo=autoShow;
        if(demo){s.light=false;s.sun=0;}
    }
    void mark(int id){
        last=id;messageAge=0;
        if(!(memory&(1u<<id))){
            memory|=1u<<id;
            ++s.discoveries;
        }
    }
    void action(int id){
        if(id==1)s.light=!s.light;
        if(id==2){if(s.pourTime<12)return;s.pourTime=0;}
        if(id==3){if(s.windTime<9)return;s.windTime=0;}
        if(id==4){if(s.antTime<13)return;s.antTime=0;}
        s.paused=false;mark(id);
    }
    bool lampHit(float u,float v)const{
        // 把点击射线变换到灯罩局部空间，旋转视角与缩放后仍能选中。
        V o=ry(cam.eye-V{-7.25f,4.67f,-3.25f},-.31f);
        V d=ry(cam.z+cam.x*((2*u-1)*cam.aspect/cam.focal)+cam.y*((1-2*v)/cam.focal),-.31f);
        float enter=.01f,leave=100.f;
        auto slab=[&](float p,float v,float radius){
            if(fabsf(v)<.00001f)return fabsf(p)<=radius;
            float a=(-radius-p)/v,b=(radius-p)/v;
            enter=std::max(enter,std::min(a,b));leave=std::min(leave,std::max(a,b));
            return enter<=leave;
        };
        return slab(o.x,d.x,2.24f)&&slab(o.y,d.y,.68f)&&slab(o.z,d.z,1.09f);
    }
    void point(float u,float v,bool click=false){
        V p=cam.ground(u,v);
        if(length(p)>18)return;
        s.pointer=p;lastMove=s.t;
        if(click&&hypotf(p.x/6.3f,p.z/3.9f)<1.02f){ripple=0;mark(5);}
    }
    void sequence(){
        float t=s.t;
        constexpr float cues[]={1.9f,7.4f,14.1f,22.2f,26.3f,33.8f,42.5f};
        constexpr int act[]={1,5,2,3,4,1,1};
        while(demoStep<7 && t>=cues[demoStep]){
            int k=act[demoStep++];
            if(k==5){ripple=0;mark(5);}else action(k);
        }
        if(t>6 && t<12.8f){
            s.pointer={3.4f*sinf((t-9.1f)*.78f),.325f,1.10f+.5f*sinf(t)};
            lastMove=t;
        }
        if(t>37&&t<43){s.pointer={3.6f*sinf(t*1.38f),.325f,.5f};lastMove=t;}
        float river=envelope(t,4,10,15,20),storm=envelope(t,20,23,25,28);
        float antShot=envelope(t,27.4f,31.1f,33.8f,36.4f),scope=envelope(t,34,39,43.5f,48);
        cam.yaw=.13f-.37f*sinf(t*.19f)+.43f*scope;
        cam.elevation=.54f-.22f*river+.20f*storm+.54f*antShot-.22f*scope;
        cam.yaw+=.48f*antShot+.44f*scope*sinf((t-40.f)*1.21f);
        cam.at={-1.15f*river+antShot*s.bug.x*.985f,.7f+.74f*scope-.13f*antShot,1.18f*river+s.bug.z*antShot};
        zoom=23.5f-11.7f*river-6*storm-18.34f*antShot-16.6f*scope;
        if(cam.aspect<.8f){
            // 竖幅在开灯、倒水时依次朝光源和壶嘴横移，转向特写再收紧。
            float light=envelope(t,0,1.2f,3.1f,7);
            float pour=envelope(t,12,15,17,21);
            cam.at.x+=3.15f*pour-4.45f*light;
            cam.at.y+=1.36f*light;
            zoom*=.755f+.06f*antShot;
        }
        cam.range=zoom;
    }
    void tick(float dt,float aspect){
        cam.update(aspect);
        if(s.paused||help){if(!help){cam.range=zoom;cam.update(aspect);}s.eye=cam.eye;return;}
        s.t+=dt;ripple+=dt;messageAge+=dt;s.gazeTime+=dt;
        s.pourTime+=dt;s.windTime+=dt;s.antTime+=dt;
        s.sun+=((s.light?1.f:0.f)-s.sun)*(1-expf(-2.1f*dt));
        s.water=envelope(s.pourTime,1.06f,4.35f,7.1f,12.f);
        s.wind=envelope(s.windTime,0,1.35f,5.2f,9.f);
        s.ant=envelope(s.antTime,0,.78f,12.f,13.f);
        float a=sat(s.antTime/13.f);
        float bx=-9+18*a;
        float bz=mixf(2.47f+.23f*sinf(.95f*bx+.25f),1.18f,smooth(4.7f,6.72f,fabsf(bx)));
        float edge=hypotf(bx/6.3f,bz/3.9f);
        s.bug={bx,.012f+.315f*(1-smooth(.94f,1.06f,edge)),bz};
        if(demo)sequence();
        if(demo && s.t>demoDuration)demo=false;
        cam.range+=(zoom-cam.range)*(1.f-expf(-12*dt));
        cam.update(aspect);s.eye=cam.eye;
        s.cursor=1-smooth(1.03f,2.1f,s.t-lastMove);
        if(s.cursor>.6f&&hypotf(s.pointer.x/6.3f,s.pointer.z/3.9f)<1.f){
            hover+=dt;if(hover>.72f && !(memory&32))mark(5);
        }else hover=0;
        // 至少三类干预后开始调查，等待洪水退去再施工。
        if(s.discoveries>=3&&s.t>5&&s.pourTime>=12.f && (!demo || s.t>30.8f) && s.build<1){
            if(s.build==0){last=6;messageAge=0;}
            s.build=std::min(1.f,s.build+dt/7.f);
        }
        life::people(nullptr,s,dt);
        if(s.build>=1&&!s.seen){
            scan+=dt;
            if(scan>2.1f){s.seen=true;s.gazeTime=0;last=7;messageAge=0;}
        }
    }
};
