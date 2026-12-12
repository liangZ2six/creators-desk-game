#pragma once
#include "world.h"

// 河道、步道和船共用这条曲线，保证相机靠近时两岸依旧相接。
inline float cityRiver(float x){return 1.77f+.23f*sinf(.95f*x+.25f);}

namespace canal {
constexpr float grass=.32f,road=.325f,shore=.455f;
constexpr Color patina=0x207470, blue=0x205563, cream=0xffe3b3, cornice=0xffefc9,
    amber=0xffc96c, gold=0xd69440, bronze=0x795135, wood=0x684332, coal=0x263941,
    ink=0x18363c, terracotta=0xb7452b, vermilion=0xdb5131, plaster=0xecd9b0;
inline V up(){return {0,1,0};}
inline float rand01(unsigned n){
    n^=n>>16;n*=0x7feb352d;n^=n>>15;n*=0x846ca68b;n^=n>>16;
    return float(n&65535u)/65535.f;
}
inline Color tint(Color c,float f){
    auto channel=[&](int shift){return unsigned(std::min(255.f,((c>>shift)&255)*f))<<shift;};
    return channel(16)|channel(8)|channel(0);
}
inline V flat(float x,float z,float y=grass){return {x,y,z};}
inline void post(Mesh&m,V p,float h,float r,Color col,Mat mat=Plain,int n=10){
    m.rod(p,p+up()*h,r,col,mat,n);
}
inline void disk(Mesh&m,V p,float r,float h,Color col,Mat mat=Plain,int n=40){
    post(m,p,h,r,col,mat,n);
}
inline void light(Mesh&m,V p,float h=.32f){
    post(m,p,.048f,.032f,bronze,Metal,6);
    post(m,p,h-.06f,.011f,ink,Metal,6);
    post(m,p+up()*(h-.103f),.014f,.034f,gold,Brass,6);
    m.tube(p+up()*(h-.089f),p+up()*(h-.022f),.026f,.037f,0xffcf76,Glow,6);
    m.tube(p+up()*(h-.022f),p+up()*h,.048f,.009f,coal,Metal,6);
    m.ball(p+up()*h,{.011f,.017f,.011f},amber,Brass,6,4);
}
inline float edge(float x){return 3.9f*sqrtf(std::max(0.f,1.f-x*x/(6.3f*6.3f)));}
inline float frontEnd(float sign){
    float lo=0,hi=6.3f;
    for(int i=0;i<24;i++){
        float x=(lo+hi)*.5f;
        if(edge(sign*x)>cityRiver(sign*x)+shore)lo=x;else hi=x;
    }
    return sign*lo;
}
inline void island(Mesh&m,bool front){
    // 切片铺设两岸。上层是草皮，下层模拟桌上微缩模型的深色包边。
    float lo=front?frontEnd(-1):-6.3f,hi=front?frontEnd(1):6.3f;
    auto slice=[&](int i,bool farSide){
        float x=lo+(hi-lo)*(.5f-.5f*cosf(PI*i/160));
        float e=edge(x);
        return flat(x,front?(farSide?cityRiver(x)+shore:e):
                            (farSide?-e:std::min(e,cityRiver(x)-shore)));
    };
    for(int i=0;i<160;i++){
        V a=slice(i,true),b=slice(i,false),c=slice(i+1,false),d=slice(i+1,true);
        if(i)m.tri(a,b,c,0x82934e,Leaf);
        if(i!=159)m.tri(c,d,a,0x82934e,Leaf);
        auto rim=[&](V s,V t,bool canal){
            auto band=[&](float bottom,float top,Color col,Mat mat){
                m.quad(flat(s.x,s.z,bottom),flat(t.x,t.z,bottom),
                       flat(t.x,t.z,top),flat(s.x,s.z,top),col,mat);
            };
            if(canal){
                band(.001f,.26f,tint(0x958778,.78f+rand01(i)*.28f),Plain);
                band(.26f,.32f,plaster,Plain);
                m.beam(s,t,.055f,.035f,tint(plaster,.88f+rand01(i+87)*.15f));
            }else{
                band(.001f,.055f,bronze,Brass);
                band(.055f,.194f,0x135355,Glass);
                band(.194f,.22f,amber,Brass);
                band(.22f,.285f,0x285d53,Glass);
                band(.285f,.32f,0x9ba24d,Leaf);
            }
        };
        rim(d,a,front);
        rim(b,c,!front&&b.z<edge(b.x)-.0001f);
    }
}
inline void pavement(Mesh&m){
    island(m,false);island(m,true);
    // 人行道路面由拱桥接到内街。河滩随曲线偏移，交叉处略微抬高。
    for(int side:{-1,1}){
        const float end=side>0?4.35f:5.42f;
        for(int i=0;i<86;i++){
            float a=-end+2*end*i/86,b=-end+2*end*(i+1)/86;
            float za=cityRiver(a)+side*.69f,zb=cityRiver(b)+side*.69f;
            float w=.184f;
            m.quad(flat(a,za-w,road),flat(a,za+w,road),flat(b,zb+w,road),
                   flat(b,zb-w,road),tint(0xebcd9d,.93f+.08f*rand01(i+21)));
            for(int k:{-1,1})
                m.beam(flat(a,za+k*w),flat(b,zb+k*w),.026f,.016f,plaster);
        }
    }
    m.box({0,.322f,-1.12f},{10,.0065f,.39f},0xe4c596);
    for(int k:{-1,1}){
        m.box({0,.325f,-1.12f+k*.2f},{10,.01f,.035f},plaster);
        m.box({0,.322f,k*.85f},{.43f,.006f,.62f},0xe4c596);
    }
    for(float x:{-2.35f,2.2f}){
        float a=-2.6f,b=cityRiver(x)-shore;
        m.box({x,.322f,(a+b)*.5f},{.39f,.007f,b-a},0xe4c596);
        for(int k:{-1,1})
            m.box({x+.20f*k,.325f,(a+b)*.5f},{.028f,.01f,b-a},plaster);
    }
    // 广场上的圆形铜轨和方位刻度围绕观测台，中央不设建筑。
    disk(m,{0,.312f,0},1.176f,.014f,0xeac89b,Plain,72);
    for(float r:{.905f,1.123f})
        m.torus({0,.326f,0},up(),r,.011f,gold,Brass,72,5);
    for(int i=0;i<48;i++){
        float a=TAU*i/48;
        m.box(ry({0,.327f,1.068f},a),{.012f,.003f,i%3?.044f:.094f},bronze,Brass,a);
    }
}
inline void bridge(Mesh&m,float x){
    float z=cityRiver(x);
    auto p=[&](float u,float y,float v){return V{x+u,y,z+v};};
    for(int j=0;j<15;j++)
        m.box(p(0,.301f,(j-7)*.080f),{.53f,.048f,.0794f},
            tint(0xc29165,.87f+.18f*rand01(11+j)));
    for(float side:{-1.f,1.f}){
        float u=side*.25f;
        auto arch=[&](int i){float t=PI*i/18;return p(u,.092f+.170f*sinf(t),.45f*cosf(t));};
        for(int i=0;i<18;i++){
            V a=arch(i),b=arch(i+1),c=b,d=a;
            c.y=d.y=.315f;
            Color stone=tint(0xcfaa80,.8f+rand01(i)*.28f);
            if(side>0)m.quad(a,b,c,d,stone);
            else m.quad(d,c,b,a,stone);
            m.beam(a,b,.041f,.033f,cream);
        }
        for(int k:{-1,1}){
            m.box(p(u,.198f,k*.485f),{.096f,.30f,.145f},plaster);
            light(m,p(u,.34f,k*.50f),.36f);
            m.box(p(u,.409f,k*.235f),{.022f,.17f,.026f},coal);
        }
        m.rod(p(u,.5f,-.5f),p(u,.5f,.5f),.014f,bronze,Brass,6);
        m.rod(p(u,.421f,-.5f),p(u,.421f,.5f),.008f,coal,Metal,6);
        for(int i=-5;i<=5;i++)
            m.box(p(u,.399f,i*.084f),{.009f,.174f,.008f},coal);
    }
}

// 以店面朝向为局部 +Z，按墙长划分开间。门、百叶窗和雨篷与立面一起转动。
struct StreetHouse{
    float x,z,w,d;
    int floors,palette;
    float yaw;
};
constexpr StreetHouse houses[]={
    {-4.91f,-1.737f,.68f,.61f,2,2,.18f},{-4.09f,-1.81f,.74f,.70f,3,3,.08f},
    {-3.13f,-1.86f,.89f,.69f,2,1,-.03f},{-3.57f,-2.56f,.67f,.62f,3,4,.05f},
    {-2.85f,-2.84f,.59f,.53f,2,0,.16f},{-1.78f,-3.06f,.62f,.57f,3,3,.097f},
    {-.98f,-3.15f,.72f,.68f,2,1,-.05f},{-.24f,-3.18f,.58f,.6f,3,5,-.05f},
    {.54f,-3.19f,.74f,.61f,2,0,-.1f},{1.53f,-3.06f,.87f,.61f,3,2,-.18f},
    {2.62f,-2.75f,.65f,.58f,2,1,-.19f},{3.35f,-2.59f,.62f,.53f,2,0,-.16f},
    {4.02f,-2.28f,.58f,.58f,3,4,-.10f},{4.76f,-1.76f,.65f,.553f,2,2,-.25f},
    {2.83f,-1.81f,.67f,.67f,2,3,-.04f},{3.55f,-1.80f,.59f,.68f,2,1,-.09f},
    {-5.6f,-.16f,.67f,.72f,2,5,.23f},{-4.86f,-.21f,.67f,.80f,2,1,.09f},
    {-4.09f,-.29f,.68f,.80f,3,0,.07f},{-3.17f,-.28f,.90f,.804f,2,2,.02f},
    {-1.67f,-.275f,.66f,.65f,2,0,.04f},{1.58f,-.29f,.59f,.76f,2,2,-.04f},
    {2.96f,-.285f,.79f,.80f,2,1,-.045f},{5.56f,-.205f,.66f,.70f,2,0,-.27f},
    {-4.6f,.65f,.72f,.60f,1,3,.05f},{-3.74f,.567f,.73f,.426f,2,1,.125f},
    {-3.0f,.493f,.58f,.35f,1,4,.12f},{1.53f,.635f,.64f,.70f,1,5,-.08f},
    {2.98f,.495f,.66f,.52f,1,3,.15f},{3.72f,.408f,.61f,.44f,1,0,.16f},
    {-.45f,-1.94f,.65f,.82f,2,4,.06f},{-1.58f,.401f,.71f,.36f,1,1,-.05f},
    {-2.52f,2.94f,.65f,.50f,1,1,.18f},{-1.76f,3.05f,.70f,.61f,2,3,.08f},
    {-1.06f,3.16f,.58f,.57f,1,0,-.06f},{2.35f,3.145f,.52f,.385f,1,4,.14f},
};
inline void house(Mesh&m,StreetHouse h,int seed){
    constexpr Color walls[]={0xf4d3a2,0xdfab71,0xffedcc,0xd78055,0x94c7b0,0xeac490};
    constexpr Color roofs[]={0xb44329,0x2d7175,0xd6542c,0x274e5a,0xac3822,0x367f74};
    float yaw=h.yaw,x=h.w*.5f,z=h.d*.5f;
    int pal=h.palette;
    V o=flat(h.x,h.z);
    Color wall=walls[pal],roof=roofs[pal];
    auto p=[&](float a,float b,float c){return o+ry({a,b,c},yaw);};
    auto block=[&](float a,float b,float c,V size,Color col,Mat mat=Plain){
        m.box(p(a,b,c),size,col,mat,yaw);
    };
    float storey=.267f+.025f*rand01(seed*17),height=storey*h.floors+.05f;
    float peak=height+h.w*(.33f+.13f*rand01(seed*7+12));
    block(0,height*.5f,0,{h.w,height,h.d},wall);
    block(0,.041f,0,{h.w+.036f,.083f,h.d+.032f},tint(wall,.67f));
    for(int side:{-1,1}){
        for(int v:{-1,1})block(x*side,height*.5f,z*v,{.031f,height,.034f},plaster);
        float a=side*x,b=side*z;
        m.tri(p(-a,height,b),p(a,height,b),p(0,peak,b),wall);
        block(0,height-.012f,b,{h.w+.04f,.035f,.032f},cornice);
        block(0,height+.086f,b,{.083f,.095f,.023f},coal);
        block(0,height+.086f,b+side*.012f,{.044f,.067f,.012f},amber,Window);
        float out=a+.046f*side,edgeZ=z+.046f,eave=height-.03f;
        m.quad(p(0,peak,-edgeZ*side),p(0,peak,edgeZ*side),
               p(out,eave,edgeZ*side),p(out,eave,-edgeZ*side),roof);
        m.beam(p(out,eave,-edgeZ),p(out,eave,edgeZ),.026f,.039f,tint(roof,.68f));
        for(int v:{-1,1})m.beam(p(0,peak,edgeZ*v),p(out,eave,edgeZ*v),.028f,.035f,
                                seed%3?cornice:tint(roof,.75f));
        for(int i=1;i<=6;i++){
            float f=i/7.f;
            float y=peak+(eave-peak)*f;
            m.beam(p(out*f,y,-edgeZ),p(out*f,y,edgeZ),.014f,.013f,tint(roof,.84f));
        }
        for(int i=0;i<10;i++){
            float v=edgeZ*(-.96f+i*.215f);
            m.beam(p(0,peak,v),p(out,eave,v),.009f,.009f,tint(roof,1.11f));
        }
    }
    m.rod(p(0,peak,-z-.063f),p(0,peak,z+.063f),.023f,tint(roof,1.19f),Plain,7);
    if(seed%4!=1){
        block(x*.52f,peak-.047f,-z*.43f,{.087f,.34f,.081f},tint(wall,.84f));
        block(x*.52f,peak+.113f,-z*.43f,{.109f,.042f,.11f},terracotta);
        block(x*.52f,peak+.136f,-z*.43f,{.057f,.008f,.056f},coal);
    }
    for(int j=1;j<h.floors;j++)
        block(0,j*storey+.032f,0,{h.w+.02f,.019f,h.d+.02f},plaster);
    for(int k=0;k<4;k++){
        float half=k%2?z:x,depth=k%2?x:z,ang=yaw+k*PI*.5f;
        int bays=half>.35f?3:2;
        if(half<.265f)bays=1;
        auto panel=[&](float u,float y,float d,V size,Color c,Mat mat=Plain){
            m.box(o+ry({u,y,depth+d},ang),size,c,mat,ang);
        };
        for(int j=0;j<h.floors;j++)for(int i=0;i<bays;i++){
            float u=half*((2*i+1.f)/bays-1.f),cy=storey*(j+.59f)+.019f;
            if(k==0&&!j&&i==bays/2){
                panel(u,.106f,.015f,{.135f,.215f,.036f},ink);
                panel(u,.10f,.036f,{.094f,.176f,.012f},seed%2?wood:patina);
                panel(u,.152f,.044f,{.057f,.048f,.01f},amber,Window);
                panel(u,.012f,.065f,{.159f,.023f,.09f},plaster);
            }else{
                panel(u,cy,.006f,{.113f,.165f,.020f},coal);
                bool lit=rand01(seed*548+j*13+i*28+k*33)>.28f;
                panel(u,cy,.018f,{.082f,.135f,.011f},lit?0xffc267:0x57717c,lit?Window:Glass);
                panel(u,cy+.022f,.026f,{.099f,.012f,.011f},ink);
                if(k!=2){
                    panel(u,cy,.025f,{.009f,.139f,.013f},ink);
                    panel(u,cy-.087f,.019f,{.142f,.022f,.067f},cornice);
                    if(!(seed%3)&&k==0)for(int q:{-1,1})
                        panel(u+q*.078f,cy,.01f,{.034f,.165f,.02f},patina);
                }
            }
        }
    }
    if(seed%3!=1 && h.d>.45f){
        Color fabric=seed%3==0?vermilion:patina;
        for(int i=-4;i<=4;i++){
            float a=x*.21f*(i-.50f),b=x*.21f*(i+.50f);
            Color cloth=i%2?cream:fabric;
            m.quad(p(a,.285f,z),p(a,.232f,z+.124f),p(b,.232f,z+.124f),p(b,.285f,z),cloth);
            block((a+b)*.5f,.216f,z+.124f,{b-a,.038f,.016f},cloth);
        }
    }
}

// 钟楼有四面独立表盘，指针在动态网格中运动。
inline V clockFace(int side){
    return flat(-1.29f,-2.12f,1.87f)+ry({0,0,.367f},side*PI*.5f);
}
inline void clockTower(Mesh&m){
    V o=flat(-1.29f,-2.12f);
    auto layer=[&](float y,float w,float h,Color col,Mat mat=Plain){
        m.box(o+up()*y,{w,h,w},col,mat);
    };
    layer(.66f,.642f,1.32f,0xcd754b);layer(.075f,.755f,.15f,plaster);
    for(int i=0;i<3;i++)layer(.365f+i*.326f,.681f,.036f,cornice);
    layer(1.17f,.762f,.098f,cream);layer(1.255f,.83f,.074f,patina);
    layer(1.55f,.681f,.609f,0xe19c66);
    layer(1.868f,.812f,.094f,cream);layer(1.94f,.887f,.068f,blue);
    for(int side=0;side<4;side++){
        float yaw=side*PI*.5f;
        auto p=[&](float x,float y,float z){return o+ry({x,y,z},yaw);};
        m.box(p(.319f,.607f,.319f),{.064f,1.216f,.064f},plaster);
        m.box(p(.331f,1.556f,.331f),{.059f,.611f,.059f},plaster);
        for(int j=0;j<3;j++)for(int i:{-1,1}){
            float y=.219f+j*.329f;
            m.box(p(.116f*i,y,.322f),{.149f,.234f,.029f},cream,Plain,yaw);
            m.box(p(.116f*i,y,.338f),{.112f,.209f,.016f},ink,Plain,yaw);
            m.box(p(.116f*i,y,.35f),{.075f,.164f,.013f},amber,Window,yaw);
            m.box(p(.116f*i,y+.009f,.36f),{.088f,.016f,.012f},bronze,Plain,yaw);
        }
        V center=clockFace(side),n=ry({0,0,1},yaw);
        m.rod(center-n*.046f,center,.271f,blue,Metal,32);
        m.torus(center,n,.256f,.021f,amber,Brass,36,7);
        m.rod(center,center+n*.008f,.22f,0xffe19b,Window,32);
        for(int i=0;i<12;i++){
            float a=TAU*i/12;
            V radial=ry({sinf(a),cosf(a),0},yaw);
            m.beam(center+n*.012f+radial*(i%3?.181f:.153f),center+n*.012f+radial*.217f,
                   .014f,.014f,coal);
        }
        m.rod(center,center+n*.048f,.024f,ink,Metal,8);
        V a=p(-.444f,1.968f,.444f),b=p(.444f,1.968f,.444f),cap=p(0,2.74f,0);
        m.tri(a,b,cap,0x16706b);
        m.rod(a,cap,.017f,gold,Brass,6);
        m.tri(p(-.122f,1.974f,.449f),p(.122f,1.974f,.449f),p(0,2.119f,.449f),plaster);
        m.ball(p(0,2.027f,.449f),{.031f,.031f,.031f},amber,Window,8,5);
        post(m,p(0,1.978f,.447f),.082f,.005f,gold,Brass,6);
    }
    V top=o+up()*2.666f;
    post(m,top,.42f,.015f,gold,Brass);
    m.ball(top+up()*.09f,{.083f,.09f,.083f},amber,Brass);
    m.ball(top+up()*.42f,{.024f,.03f,.024f},amber,Glow);
}
inline void hands(Mesh&m,float time){
    for(int i=0;i<4;i++){
        V center=clockFace(i);
        for(int j=0;j<2;j++){
            float a=j?time*.21f+.99f:time*.0175f-.85f;
            V hand=ry({sinf(a),cosf(a),0},i*PI*.5f),axis=ry({0,0,.021f+j*.015f},i*PI*.5f);
            m.rod(center+axis-hand*.033f,center+axis+hand*(j?.184f:.134f),j?.009f:.015f,ink,Metal,6);
        }
    }
}
inline void guild(Mesh&m){
    V o=flat(.875f,-2.113f);
    auto floor=[&](float y,float r,float h,Color c,Mat mat=Plain){
        disk(m,o+up()*y,r,h,c,mat,32);
    };
    floor(0,.651f,.107f,plaster);floor(.105f,.543f,.682f,0xe9cca1);
    floor(.73f,.649f,.068f,cornice);floor(.79f,.665f,.058f,patina);
    floor(.844f,.577f,.244f,0xe4c089);floor(1.076f,.624f,.047f,amber,Brass);
    for(int i=0;i<16;i++){
        float a=TAU*i/16;
        V n=ry({0,0,1},a);
        m.box(o+n*.541f+up()*.424f,{.148f,.52f,.022f},coal,Plain,a);
        m.box(o+n*.56f+up()*.427f,{.103f,.427f,.023f},0xfacd93,Window,a);
        for(int j:{-1,1})
            m.box(o+n*.581f+up()*(.42f+j*.11f),{.116f,.013f,.017f},bronze,Plain,a);
        m.box(o+n*.578f+up()*.972f,{.098f,.19f,.036f},patina,Plain,a);
        m.box(o+n*.599f+up()*.971f,{.063f,.139f,.018f},amber,Window,a);
        V column=o+ry({0,0,.606f},a+PI/16);
        post(m,column,.753f,.031f,cornice,Plain,8);
        post(m,column+up()*.66f,.069f,.051f,plaster,Plain,8);
        post(m,column+up()*.105f,.078f,.048f,cream,Plain,8);
    }
    // 青铜肋拱顺着椭球面上升，末端汇入灯笼亭。
    V q=o+up()*1.095f;
    m.ball(q,{.584f,.595f,.584f},patina,Plain,32,18);
    for(int j=0;j<12;j++){
        auto rib=[&](int i){
            float a=PI*i/20;
            return q+ry({0,.60f*sinf(a),.59f*cosf(a)},j*TAU/12);
        };
        for(int i=0;i<9;i++)m.rod(rib(i),rib(i+1),.011f,0x9fc597,Metal,5);
    }
    floor(1.65f,.157f,.051f,bronze,Brass);floor(1.694f,.099f,.17f,amber,Window);
    for(int i=0;i<8;i++)
        post(m,o+ry({0,1.69f,.108f},i*PI/4),.172f,.012f,patina,Metal,5);
    m.tube(o+up()*1.864f,o+up()*2.07f,.161f,.012f,blue,Metal,16);
    m.ball(o+up()*2.076f,{.048f,.048f,.048f},gold,Brass);
}
inline V millHub(){return flat(4.383f,-.12f,1.57f)+V{0,0,.57f};}
inline void windmill(Mesh&m){
    V p=flat(4.383f,-.12f);
    m.tube(p,p+up()*1.283f,.455f,.284f,cornice,Plain,24);
    post(m,p,.115f,.47f,0xad7452,Plain,24);
    post(m,p+up()*.66f,.056f,.52f,wood,Plain,24);
    post(m,p+up()*1.228f,.111f,.362f,terracotta,Plain,24);
    m.tube(p+up()*1.339f,p+up()*1.827f,.432f,.009f,0xb43f2a,Plain,24);
    m.ball(p+up()*1.835f,{.04f,.05f,.04f},amber,Brass);
    for(int i=0;i<20;i++){
        float a=TAU*i/20;
        V n=ry({0,0,1},a);
        post(m,p+n*.496f+up()*.694f,.17f,.013f,wood,Plain,5);
        if(i%4)continue;
        m.box(p+n*.349f+up()*.97f,{.151f,.232f,.049f},blue,Plain,a);
        m.box(p+n*.379f+up()*.97f,{.099f,.186f,.025f},amber,Window,a);
        m.box(p+n*.431f+up()*.209f,{.167f,.261f,.062f},wood,Plain,a);
    }
    m.torus(p+up()*.861f,up(),.496f,.014f,wood,Plain,28,5);
    m.rod(millHub()-V{0,0,.35f},millHub(),.067f,wood,Plain,12);
}
inline void sails(Mesh&m,const State&s){
    // 风起、风止时相位连续，风平后保留原本的顺转方向。
    float f=sat(s.windTime/9.f);
    float phase=s.t*.406f+TAU*2*(f-sinf(TAU*f)/TAU)+.76f;
    V hub=millHub();
    for(int i=0;i<4;i++){
        float a=phase+i*PI*.5f;
        V axis={cosf(a),sinf(a),0},n={-axis.y,axis.x,0};
        auto p=[&](float u,float v){return hub+u*axis+v*n;};
        m.beam(hub,p(.875f,0),.033f,.036f,wood);
        m.beam(p(.268f,.088f),p(.859f,.166f),.016f,.024f,wood);
        for(int j=0;j<=6;j++){
            float r=.261f+.099f*j;
            m.beam(p(r,-.02f),p(r,.11f+.013f*j),.016f,.019f,bronze);
            if(!j)continue;
            m.quad(p(r-.09f,.009f),p(r,.009f),p(r,.084f+.013f*j),p(r-.09f,.071f+.013f*j),
                   j==5?vermilion:cream);
        }
    }
    m.rod(hub,hub+V{0,0,.057f},.086f,patina,Metal,16);
    m.ball(hub+V{0,0,.062f},{.065f,.065f,.045f},amber,Brass);
}

// 公共空间里的木凳、双色阳伞、码头缆桩与小摊。座位和伞避开行人路线。
inline void bench(Mesh&m,V p,float yaw){
    auto part=[&](float x,float y,float z,V sz,Color c){
        m.box(p+ry({x,y,z},yaw),sz,c,Plain,yaw);
    };
    for(int j:{-1,1}){
        part(.144f*j,.04f,0,{.026f,.08f,.103f},ink);
        part(.144f*j,.106f,-.04f,{.017f,.10f,.018f},ink);
    }
    for(int i=-1;i<=1;i++)part(0,.08f,.032f*i,{.374f,.016f,.028f},wood);
    part(0,.145f,-.043f,{.374f,.046f,.014f},0x8c492b);
}
inline void umbrella(Mesh&m,V p,Color cloth){
    post(m,p,.348f,.012f,bronze,Brass,6);
    disk(m,p,.081f,.027f,patina,Metal,8);
    disk(m,p+up()*.104f,.137f,.019f,cream,Plain,12);
    for(int i=0;i<12;i++){
        V a=p+ry({0,.318f,.246f},i*PI/6),b=p+ry({0,.318f,.246f},(i+1)*PI/6);
        Color c=i%2?cloth:cornice;
        m.tri(p+up()*.445f,a,b,c);
        m.tri(a,(a+b)*.5f-up()*.043f,b,c);
        m.rod(p+up()*.343f,a,.004f,bronze,Brass,4);
    }
    m.ball(p+up()*.446f,{.019f,.022f,.019f},amber,Brass,7,5);
    for(int i=0;i<3;i++){
        V q=p+ry({0,0,.205f},TAU*i/3);
        post(m,q,.071f,.022f,blue,Metal,6);
        post(m,q+up()*.07f,.02f,.052f,cloth,Plain,8);
    }
}
inline void quay(Mesh&m){
    for(float x:{-4.32f,-3.25f,-1.35f,.013f,1.36f,3.04f,4.20f}){
        for(int j:{1,-1}){
            float z=cityRiver(x)+j*.487f;
            light(m,flat(x,z),.344f);
        }
    }
    for(float x:{-4.32f,-2.09f,-.62f,.64f,1.94f,3.09f,4.24f})light(m,flat(x,-.886f));
    for(float x:{-1.95f,2.61f})light(m,flat(x,-1.372f));
    for(int i=0;i<20;i++){
        float x=-4.59f+i*.49f;
        if(fabsf(x+2.35f)<.47f||fabsf(x-2.2f)<.47f)continue;
        for(float side:{-1.f,1.f}){
            V p=flat(x,cityRiver(x)+side*.431f,.043f);
            post(m,p,.319f,.027f,wood,Plain,7);
            post(m,p+up()*.287f,.019f,.032f,amber,Brass,7);
            post(m,p+up()*.303f,.042f,.030f,ink,Plain,7);
        }
    }
    umbrella(m,flat(-3.626f,2.881f),vermilion);
    for(float x:{.03f,.687f,1.333f})umbrella(m,flat(x,cityRiver(x)+1.215f),
                                              x>.4f&&x<1.f?patina:vermilion);
    for(float x:{-3.208f,-.48f,1.855f})
        bench(m,flat(x,cityRiver(x)+1.036f),PI+.18f*cosf(x));
    bench(m,flat(-5.42f,.81f),-.1f);
    bench(m,flat(4.99f,.593f),.22f);
    // 在河口用木栈桥和木桩中断步道，避免船头藏进陆地。
    for(float x:{-4.59f,.676f,3.393f}){
        float z=cityRiver(x)-.527f;
        for(int j=-4;j<=4;j++){
            float dx=j*.061f;
            m.box({x+dx,.241f,z+.122f},{.057f,.046f,.224f},tint(0x99623b,.91f+.15f*rand01(55+j)));
        }
        for(int j:{-1,1})post(m,{x+.251f*j,.012f,z+.20f},.29f,.026f,ink,Metal,7);
        for(int j=0;j<3;j++)
            m.box({x,.305f-j*.02f,z+.047f*j},{.28f,.025f,.055f},wood);
    }
}

// 先收集树的位置。其余地块补低矮灌木和花丛，树冠单独受风。
struct Tree{float x,z,h; int kind;};
constexpr Tree grove[]={
    {-5.76f,.62f,.84f,0},{-5.54f,.97f,.56f,1},{-5.29f,1.03f,.37f,0},
    {-5.18f,.43f,.64f,2},{-4.15f,.557f,.54f,1},{-5.41f,-.91f,.59f,0},
    {-5.51f,-1.27f,.83f,2},{-4.56f,-2.18f,.72f,1},{-4.61f,-2.43f,.94f,2},
    {-3.96f,-2.74f,1.03f,2},{-2.48f,-3.29f,.68f,0},{-2.22f,-3.18f,1.16f,2},
    {-2.08f,-2.55f,.83f,2},{-2.013f,-1.72f,.52f,0},{-2.735f,-.785f,.52f,1},
    {-.923f,-.788f,.66f,2},{-.726f,-.841f,.39f,0},{.79f,-.803f,.53f,1},
    {.972f,-.673f,.765f,2},{-1.165f,.674f,.645f,0},{1.113f,.609f,.56f,1},
    {-.554f,-3.631f,.56f,2},{.188f,-3.55f,.95f,2},{1.82f,-1.632f,.77f,2},
    {1.785f,-2.194f,.66f,0},{2.112f,-2.877f,.94f,2},{2.42f,-3.168f,.75f,1},
    {3.824f,-2.756f,.94f,2},{4.336f,-2.011f,.77f,2},{5.237f,-1.59f,.73f,0},
    {5.159f,-.703f,.93f,2},{5.799f,-.835f,.61f,0},{3.498f,-.615f,.66f,1},
    {5.157f,.512f,.5f,2},{5.578f,.535f,.72f,0},{5.892f,.52f,.42f,1},
    {-3.985f,3.00f,.38f,0},{-3.14f,3.212f,.49f,2},{-2.976f,3.082f,.619f,0},
    {-1.323f,3.631f,.53f,0},{-.66f,3.355f,.58f,2},{-.578f,3.653f,.37f,1},
    {-.13f,3.557f,.48f,0},{.261f,3.627f,.44f,1},{.814f,3.619f,.318f,0},
    {1.83f,3.319f,.566f,0},{2.805f,3.032f,.634f,2},{2.952f,2.879f,.461f,0},
    {3.079f,2.716f,.44f,0},{4.115f,2.523f,.371f,1},{4.184f,2.686f,.396f,2}
};
inline void planting(Mesh&m){
    unsigned k=0;
    for(Tree tree:grove){
        V p=flat(tree.x,tree.z);
        float h=tree.h;
        m.tube(p,p+up()*(h*.624f),.038f*h,.019f*h,wood,Plain,7);
        for(int i=0;i<6;i++){
            V a=p+ry({0,.027f,.105f*h},i*TAU/6);
            float r=.048f+h*.044f*rand01(++k);
            m.ball(a,{r,r*(.52f+rand01(k+10)),r},i%2?0x5c8637:0x3d6744,Leaf,7,4);
        }
    }
    // 小丘、野花沿外缘成簇出现，给靠近镜头的草地留出景深参照。
    for(int i=0;i<310;i++){
        float f=TAU*rand01(i*11),r=.91f+.084f*rand01(i+846);
        float x=6.3f*r*cosf(f),z=3.9f*r*sinf(f);
        float nearest=std::abs(z-cityRiver(x));
        if(nearest<.96f||std::abs(z+1.12f)<.255f)continue;
        if(z>1&&z<3.49f&&x>-.65f&&x<1.7f)continue;
        if(z>2.47f&&z<3.17f&&x>3.12f&&x<4.05f)continue;
        V p=flat(x,z);
        float w=.031f+.088f*rand01(i*33);
        m.ball(p,{w,w*(.46f+rand01(i+9)),w},i%2?0x628939:0x407346,Leaf,7,4);
        if(i%4)continue;
        for(int j=0;j<4;j++){
            V q=p+ry({0,w*1.09f,w*.615f},j*1.57f);
            m.ball(q,{.024f,.018f,.024f},i%3?cream:vermilion,Plain,5,3);
        }
    }
}
inline void canopy(Mesh&m,const State&s){
    unsigned i=0;
    for(Tree tree:grove){
        float h=tree.h;
        float phase=s.t*3.2f+tree.x*.93f+tree.z;
        float bend=.008f*sinf(phase)+s.wind*(.31f+.073f*sinf(phase*2.25f));
        V p=flat(tree.x,tree.z),direction={bend,1-.5f*bend*bend,.16f*bend};
        Color c=tree.kind==0?0x43843b:tree.kind==1?0xa7af34:0x1c6147;
        float v=.82f+.30f*rand01(++i);
        V root=p+up()*(h*.32f);
        if(tree.kind==2){
            for(int j=0;j<3;j++){
                V a=root+direction*(j*.163f*h);
                m.tube(a,a+direction*(.373f*h),h*(.16f-j*.024f),.007f,tint(c,v+j*.12f),Leaf,8);
            }
        }else{
            for(int j=0;j<3;j++){
                float r=h*(.18f+.043f*rand01(i*83+j));
                V q=root+direction*(h*(.321f+j*.08f))+ry({0,0,h*(.155f-.038f*j)},i+j*TAU/3);
                m.ball(q,{r,r*(1.09f+.09f*j),r},tint(c,v+j*.086f),Leaf,8,5);
            }
        }
    }
}
// 两条航线分别在拱桥之间往返。船速在折返点降为零，船首沿着曲线平滑调头。
inline void boat(Mesh&m,const State&s,float middle,float range,float phase,Color hull){
    float a=phase+s.t*(middle==0?.36f:.55f);
    float x=middle+range*sinf(a);
    float heading=atan2f(-.2185f*cosf(.95f*x+.25f),1.f)+PI*smooth(-.31f,.31f,-cosf(a));
    float roll=.007f*sinf(s.t*4+phase)+s.water*.011f*sinf(s.t*5.f+phase);
    V o=flat(x,cityRiver(x)+.035f+.024f*sinf(a*2+phase),.105f+.525f*s.water+roll);
    auto p=[&](float u,float y,float z){return o+ry({u,y+u*roll,z},heading);};
    auto deck=[&](float u,float y,float z,V size,Color c,Mat mat=Plain){
        m.box(p(u,y,z),size,c,mat,heading);
    };
    for(int i=0;i<18;i++){
        auto side=[&](int j,float r,float y){
            float angle=j*TAU/18;
            return p(.274f*r*cosf(angle),y,.108f*r*sinf(angle));
        };
        auto band=[&](float r0,float y0,float r1,float y1,Color c){
            m.quad(side(i,r0,y0),side(i,r1,y1),side(i+1,r1,y1),side(i+1,r0,y0),c);
        };
        band(.69f,-.04f,1,.059f,hull);
        band(1,.059f,1,.078f,cream);
        m.tri(p(0,.078f,0),side(i+1,1,.078f),side(i,1,.078f),0x9a6238);
        m.rod(side(i,1,.08f),side(i+1,1,.08f),.007f,wood,Plain,5);
    }
    deck(-.086f,.123f,0,{.166f,.083f,.126f},cream);
    deck(-.086f,.154f,0,{.152f,.04f,.137f},blue);
    deck(-.086f,.191f,0,{.193f,.032f,.156f},hull);
    for(int k:{-1,1})for(int j:{-1,1})
        deck(-.086f+k*.034f,.155f,j*.069f,{.054f,.034f,.006f},amber,Window);
    m.rod(p(.04f,.061f,0),p(.04f,.429f,0),.009f,bronze,Brass,6);
    m.tri(p(.042f,.378f,0),p(.22f,.146f,0),p(.042f,.121f,0),cornice);
    m.tri(p(.04f,.428f,0),p(.034f,.37f,0),p(-.074f,.401f,.022f*sinf(s.t*5)),vermilion);
    m.ball(p(.218f,.11f,0),{.016f,.024f,.016f},amber,Glow,7,4);
}
inline void aerostat(Mesh&m,const State&s){
    // 经线分片拼接球囊，吊篮和悬索共用倾斜后的挂点。
    float wind=s.wind;
    V o={-4.64f+.188f*sinf(.44f*s.t)+1.21f*wind,3.14f+.096f*sinf(.73f*s.t)-.16f*wind,
         -1.66f+.16f*cosf(.45f*s.t)};
    float yaw=.12f*s.t+wind*.28f*sinf(s.t*2);
    float tilt=.293f*wind+.045f*cosf(s.t*.88f);
    auto p=[&](float a,float y,float r){
        V v=ry({0,y,r},a+yaw);
        return o+V{v.x*cosf(tilt)+v.y*sinf(tilt),v.y*cosf(tilt)-v.x*sinf(tilt),v.z};
    };
    auto profile=[&](int ring,int facet){
        float t=-1.42f+2.99f*ring/20.f;
        float r=.465f*cosf(t)*(1.f+.28f*sinf(t))*(1.f+.028f*(facet%3!=0));
        return p(facet*TAU/48,.591f*sinf(t),r);
    };
    for(int i=0;i<48;i++){
        int band=i/3;
        for(int j=0;j<20;j++){
            Color cloth=band%2?0xc83c26:0xffda91;
            if(j==3||j==15)cloth=0xeba846;
            if(j<=2||j>=17)cloth=0x1e6865;
            if(j==12)cloth=band%2?0xb52f22:0xffeaaf;
            m.quad(profile(j,i),profile(j,i+1),profile(j+1,i+1),profile(j+1,i),
                   tint(cloth,i%3==1?1.04f:.974f),Paper);
        }
        if(i%6==0){
            V a=p(i*TAU/48,-.922f,.114f);
            m.rod(a,profile(5,i),.005f,wood,Plain,4);
            for(int k=5;k<19;k+=2)
                m.rod(profile(k,i),profile(k+2,i),.0045f,bronze,Plain,4);
        }
    }
    V a=p(0,-.96f,0),axis=unit(o-a);
    m.tube(a-axis*.057f,a+axis*.084f,.089f,.121f,0x945537,Plain,12);
    for(int k=0;k<3;k++)
        m.torus(a+axis*(k*.06f-.041f),axis,.096f+.013f*k,.011f,
                k==2?gold:wood,Brass,12,5);
    m.rod(a+axis*.296f,a+axis*.391f,.053f,0xff9935,Glow,9);
    m.rod(a+axis*.342f,a+axis*.411f,.098f,bronze,Brass,14);
    for(int j:{-1,1}){
        V q=p(j*1.57f,-.849f,.049f);
        m.ball(q,{.042f,.054f,.042f},j>0?blue:vermilion,Plain,8,5);
        m.ball(q+axis*.054f,{.033f,.035f,.033f},plaster,Plain,8,5);
        m.ball(q+axis*.072f,{.036f,.022f,.036f},ink,Plain,8,5);
    }
}
// 河畔小摩天轮。吊舱靠重力保持直立；涨水时停在原角度，退水后无需跳帧归位。
constexpr float wheelYaw=.265f,wheelRadius=.449f;
inline V wheelPoint(float x,float y,float z){
    return flat(3.573f,2.859f)+ry({x,y,z},wheelYaw);
}
inline void frame(Mesh&m){
    auto p=wheelPoint;
    m.box(p(0,.027f,0),{.785f,.065f,.425f},blue,Plain,wheelYaw);
    m.box(p(0,.067f,0),{.812f,.024f,.446f},gold,Brass,wheelYaw);
    for(int j:{-1,1}){
        float z=.176f*j;
        for(int i:{-1,1}){
            m.beam(p(.305f*i,.069f,z),p(0,.712f,z),.042f,.051f,patina);
            m.beam(p(.305f*i,.069f,z+.019f*j),p(0,.712f,z+.019f*j),.013f,.014f,amber,Brass);
            m.box(p(.304f*i,.079f,z),{.082f,.076f,.086f},bronze,Brass,wheelYaw);
        }
        m.beam(p(-.234f,.224f,z),p(.234f,.224f,z),.023f,.026f,patina);
    }
    m.rod(p(0,.712f,-.235f),p(0,.712f,.235f),.063f,bronze,Brass);
    for(int j:{-1,1})m.ball(p(0,.712f,.235f*j),{.036f,.036f,.036f},amber,Glow,8,6);
    light(m,p(-.393f,.09f,0),.27f);light(m,p(.393f,.09f,0),.27f);
}
inline void wheel(Mesh&m,const State&s){
    float phase=(s.t-std::clamp(s.pourTime,0.f,12.f))*TAU/12.f;
    auto point=[&](float a,float r,float z){
        return wheelPoint(r*cosf(a),.712f+r*sinf(a),z);
    };
    for(int side:{-1,1}){
        float z=.107f*side;
        V normal=ry({0,0,1},wheelYaw);
        m.torus(point(0,0,z),normal,wheelRadius,.017f,vermilion,Plain,40,5);
        m.torus(point(0,0,z),normal,wheelRadius-.076f,.012f,gold,Brass,40,5);
        for(int j=0;j<20;j++){
            float a=phase+j*TAU/20;
            m.rod(point(a,.026f,z),point(a,wheelRadius,z),.007f,cream,Plain,5);
            m.rod(point(a,wheelRadius,z),point(a+TAU/20,wheelRadius-.076f,z),.006f,patina,Metal,5);
            m.ball(point(a,wheelRadius,z+.014f*side),{.016f,.016f,.016f},
                j%2?amber:0xff7050,Glow,6,4);
        }
    }
    constexpr Color colors[]={vermilion,patina,0xf6ac37,0x388497,0xca3522};
    for(int j=0;j<10;j++){
        float a=phase+j*TAU/10;
        Color body=colors[j%5];
        m.rod(point(a,wheelRadius,-.124f),point(a,wheelRadius,.124f),.012f,bronze,Brass,6);
        V hook=point(a,wheelRadius,0);
        post(m,hook-up()*.122f,.052f,.075f,body,Plain,8);
        post(m,hook-up()*.074f,.061f,.060f,0xf7b96a,Window,8);
        for(int i=0;i<4;i++)
            post(m,hook+ry({0,-.074f,.061f},i*TAU/4+wheelYaw),.061f,.006f,coal,Metal,4);
        m.tube(hook-up()*.019f,hook,.083f,.025f,body,Plain,8);
    }
}
} // namespace canal

inline void town(Mesh&m){
    using namespace canal;
    pavement(m);
    bridge(m,-2.35f);bridge(m,2.2f);
    int seed=0;
    for(auto h:houses)house(m,h,++seed);
    clockTower(m);guild(m);windmill(m);
    quay(m);planting(m);frame(m);
}
inline void animateTown(Mesh&m,const State&s){
    canal::hands(m,s.t);
    canal::sails(m,s);
    canal::canopy(m,s);
    canal::boat(m,s,0,1.692f,-.71f,0xa33423);
    canal::boat(m,s,3.92f,.913f,1.93f,0x13626d);
    canal::boat(m,s,-3.686f,.716f,.54f,0x2b6084);
    canal::aerostat(m,s);
    canal::wheel(m,s);
}
