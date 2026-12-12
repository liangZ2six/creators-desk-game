#pragma once
#include "world.h"

// 桌面文物共用的回转剖面及曲线包边，尺寸以桌上小城为基准。
namespace atelier {
constexpr Color gold=0xe5b868, bronze=0x9d6734, patina=0x513727, ink=0x483126;
constexpr Color glaze=0xf6e4be, cobalt=0x155166;
const V Y{0,1,0};
struct Frame {
    V pos;
    float yaw;
    V p(float x,float y,float z) const { return pos+ry({x,y,z},yaw); }
    V vec(float x,float y,float z) const { return ry({x,y,z},yaw); }
};
const Frame lamp{{-7.25f,0,-3.25f},.31f}, book{{-.30f,0,-7.32f},-.054f};
const V mug{6.45f,0,-3.92f};
struct Knot { V p,n; };
inline void panel(Mesh& m,Knot a,Knot b,Knot c,Knot d,Color col,Mat mat) {
    if(dot(cross(b.p-a.p,c.p-a.p),a.n)<0)std::swap(b,d);
    m.face(a.p,b.p,c.p,a.n,b.n,c.n,col,mat);
    m.face(a.p,c.p,d.p,a.n,c.n,d.n,col,mat);
}
struct Ring {float r,y; Color c; Mat mat;};
template<size_t N>
void lathe(Mesh& m,V center,const Ring (&line)[N],int sides=56) {
    for(size_t i=1;i<N;i++){
        auto a=line[i-1],b=line[i];
        auto pt=[&](Ring q,int k) {
            float ang=TAU*k/sides;
            V r{cosf(ang),0,sinf(ang)};
            return Knot{center+r*q.r+Y*q.y,unit(r*(b.y-a.y)+Y*(a.r-b.r))};
        };
        for(int k=0;k<sides;k++)
            panel(m,pt(a,k),pt(a,k+1),pt(b,k+1),pt(b,k),b.c,b.mat);
    }
}
// path 位于垂直于 normal 的平面内。
template<class Path>
void bend(Mesh& m,int steps,Path path,V normal,float width,Color col,Mat mat,int facets=10) {
    for(int i=0;i<steps;i++) {
        float t=float(i)/steps,u=float(i+1)/steps;
        auto basis=[&](float q){return unit(cross(path(std::min(q+.0001f,1.f))-path(std::max(0.f,q-.0001f)),normal));};
        V a=path(t),b=path(u),x=basis(t),y=basis(u);
        auto section=[&](V p,V v,int j) {
            float theta=TAU*j/facets;
            V n=normal*cosf(theta)+v*sinf(theta);
            return Knot{p+width*n,n};
        };
        for(int j=0;j<facets;j++)
            panel(m,section(a,x,j),section(a,x,j+1),section(b,y,j+1),section(b,y,j),col,mat);
    }
}
inline void bankersLamp(Mesh& m) {
    const Frame& l=lamp;
    const V base=l.p(0,0,-.93f);
    auto p=[&](float x,float y,float z){return l.p(x,y,z);};
    auto rim=[&](float y,float r,float w,Color c){m.torus(base+Y*y,Y,r,w,c,Brass,52,7);};
    lathe(m,base,{
        {1.48f,0,patina,Plain},{1.52f,.07f,patina,Plain},{1.53f,.12f,bronze,Brass},
        {1.50f,.16f,gold,Brass},{1.43f,.18f,gold,Brass},{1.41f,.205f,patina,Brass},
        {1.40f,.25f,bronze,Brass},{1.36f,.30f,gold,Brass},{1.09f,.39f,bronze,Brass},
        {.58f,.44f,bronze,Brass},{.52f,.48f,patina,Brass},{.48f,.53f,gold,Brass},
        {.45f,.60f,bronze,Brass},{.35f,.65f,gold,Brass},{.28f,.70f,bronze,Brass},
        {.195f,.94f,gold,Brass},{.18f,1.14f,bronze,Brass},{.13f,1.21f,gold,Brass},
        {.13f,2.77f,bronze,Brass},{.17f,2.81f,gold,Brass},{.22f,2.96f,bronze,Brass},
        {.24f,3.03f,gold,Brass},{.22f,3.09f,gold,Brass},{.10f,3.16f,bronze,Brass}
    });
    rim(.332f,1.25f,.019f,gold); rim(.433f,.72f,.013f,patina);
    rim(.626f,.41f,.021f,gold); rim(.96f,.20f,.022f,bronze);
    rim(1.13f,.176f,.035f,gold); rim(2.8f,.157f,.03f,gold);
    for(int j=0;j<20;j++){
        V q=base+ry({.127f,0,0},j*TAU/20);
        m.rod(q+Y*1.25f,q+Y*2.73f,.009f,gold,Brass,5);
    }
    // 灯架从灯座上行，再向两端绕到玻璃罩的转轴。
    for(float k:{-1.f,1.f}){
        V side=l.vec(k,0,0);
        auto yoke=[&](float t) {
            float a=t*PI*.5f;
            return p(k*2.40f*sinf(a),3.045f+1.30f*(1-cosf(a)),-.93f*cosf(a));
        };
        bend(m,28,yoke,unit(l.vec(0,-.93f,1.30f)),.079f,gold,Brass,12);
        V joint=p(2.4f*k,4.345f,0);
        m.rod(joint-side*.255f,joint+side*.16f,.161f,bronze,Brass,24);
        m.torus(joint+side*.15f,side,.144f,.032f,gold,Brass,24,7);
        m.ball(joint+side*.165f,{.10f,.115f,.115f},gold,Brass,16,8);
    }
    m.ball(base+Y*3.10f,{.18f,.17f,.18f},gold,Brass,18,10);
    // 乳白内衬的模压玻璃灯罩。两条圆肩将柱面过渡到端盖。
    auto shade=[&](int i,int j,bool inner){
        float a=(2.f*j/44-1)*1.76f;
        float edge=i<=10 ? (.5f*PI*(10-i)/10) : (.5f*PI*(i-11)/10);
        float k=i<=10?-1.f:1.f;
        float r=std::max(.003f,cosf(edge)),u=inner?.942f:1.f;
        V q=p(k*(1.805f+.415f*u*sinf(edge)),4.22f+1.09f*r*u*cosf(a),1.065f*r*u*sinf(a));
        V n=unit(l.vec(k*sinf(edge)/.415f,r*cosf(a)/1.09f,r*sinf(a)/1.065f));
        return Knot{q,inner?-n:n};
    };
    for(int i=0;i<21;i++){
        for(int j=0;j<44;j++){
            for(bool inside:{false,true}){
                Color color=inside?0xffebc1:((j==0||j==43)?0x074937:0x087252);
                panel(m,shade(i,j,inside),shade(i+1,j,inside),shade(i+1,j+1,inside),shade(i,j+1,inside),color,inside?Ceramic:Glass);
            }
        }
        for(int j:{0,44}){
            V a=shade(i,j,false).p,b=shade(i+1,j,false).p;
            m.rod(a,b,.034f,0x064432,Glass,9);
            m.quad(a,shade(i,j,true).p,shade(i+1,j,true).p,b,0x177453,Glass);
        }
    }
    // 灯管、陶瓷端座及拉绳孔。
    m.rod(p(-1.76f,4.38f,0),p(1.76f,4.38f,0),.198f,0xffddb2,Lamp,24);
    for(float sign:{-1.f,1.f})
        m.rod(p(sign*1.69f,4.38f,0),p(sign*2.12f,4.38f,0),.239f,glaze,Ceramic,20);
    m.rod(p(1.76f,4.33f,.15f),p(1.76f,3.99f,.30f),.083f,bronze,Brass,16);
}
inline void pull(Mesh& m,const State& s){
    float tug=.14f*4*s.sun*(1-s.sun);
    float swing=(.028f+.24f*s.wind)*sinf(s.t*3.2f)+s.wind*.49f;
    const V top=lamp.p(1.76f,4.02f,.3f);
    V a=top;
    auto chain=[&](float t){
        return top+lamp.vec(t*t*swing,-(1.37f+tug-.27f*swing*swing)*t,.064f*t*sinf(s.t*3));
    };
    for(int i=1;i<=18;i++){
        V b=chain(float(i)/18);
        m.rod(a,b,.014f,bronze,Brass,5);
        m.ball(b,{.035f,.035f,.035f},gold,Brass,7,4);
        a=b;
    }
    m.tube(a,a-Y*.15f,.034f,.094f,gold,Brass,12);
    m.ball(a-Y*.16f,{.091f,.081f,.091f},bronze,Brass,12,7);
}

inline void porcelain(Mesh& m){
    const V o=mug;
    // 下沉的杯托与脚圈。口沿和托边采用同组钴蓝釉和手描金线。
    lathe(m,o,{
        {1.03f,0,glaze,Ceramic},{1.12f,.08f,glaze,Ceramic},{1.45f,.135f,glaze,Ceramic},
        {1.82f,.238f,glaze,Ceramic},{2.045f,.334f,glaze,Ceramic},{2.07f,.378f,gold,Brass},
        {2.052f,.41f,gold,Brass},{1.984f,.401f,glaze,Ceramic},{1.895f,.36f,cobalt,Ceramic},
        {1.86f,.34f,gold,Brass},{1.61f,.25f,glaze,Ceramic},{1.17f,.184f,glaze,Ceramic},
        {.99f,.179f,cobalt,Ceramic},{.05f,.173f,glaze,Ceramic}
    },72);
    lathe(m,o,{
        {.73f,.169f,glaze,Ceramic},{.81f,.186f,glaze,Ceramic},{.84f,.22f,gold,Brass},
        {.84f,.28f,cobalt,Ceramic},{.78f,.33f,gold,Brass},{.755f,.38f,glaze,Ceramic},
        {.87f,.405f,glaze,Ceramic},{1.03f,.48f,glaze,Ceramic},{1.16f,.59f,glaze,Ceramic},
        {1.27f,.75f,glaze,Ceramic},{1.36f,.95f,glaze,Ceramic},{1.43f,1.22f,glaze,Ceramic},
        {1.468f,1.50f,glaze,Ceramic},{1.481f,1.74f,glaze,Ceramic},{1.483f,1.77f,gold,Brass},
        {1.485f,1.81f,glaze,Ceramic},{1.488f,1.88f,cobalt,Ceramic},{1.49f,1.90f,gold,Brass},
        {1.501f,2.21f,cobalt,Ceramic},{1.503f,2.238f,gold,Brass},{1.507f,2.305f,cobalt,Ceramic},
        {1.514f,2.37f,glaze,Ceramic},{1.52f,2.403f,gold,Brass},{1.536f,2.48f,glaze,Ceramic},
        {1.55f,2.535f,gold,Brass},{1.538f,2.556f,gold,Brass},{1.50f,2.56f,gold,Brass},
        {1.475f,2.55f,glaze,Ceramic},{1.456f,2.51f,glaze,Ceramic},{1.436f,2.37f,glaze,Ceramic},
        {1.416f,2.17f,glaze,Ceramic}
    },96);
    // 花瓣按弧长排布，细小的星纹呼应书中的星图。
    for(int i=0;i<36;i++){
        float a=TAU*i/36;
        auto q=[&](float x,float y){return o+ry({0,2.055f+y,1.50f+y*.04f},a+x/1.50f);};
        for(int k=0;k<4;k++){
            float theta=k*PI*.5f;
            auto star=[&](float u,float d){return q(cosf(u)*d,sinf(u)*d*1.15f);};
            m.quad(q(0,0),star(theta+.7854f,.036f),star(theta,.101f),star(theta-.7854f,.036f),i%3?glaze:gold,i%3?Ceramic:Brass);
        }
    }
    const V outward=unit(V{1,0,.33f}),normal=cross(Y,outward);
    auto grip=[&](float t) {
        float a=t*PI;
        return o+outward*(1.376f+1.10f*sinf(a)+.094f*cosf(a))+Y*(1.49f+.69f*cosf(a)+.18f*sinf(2*a));
    };
    bend(m,48,grip,normal,.131f,glaze,Ceramic,16);
    bend(m,48,[&](float t){return grip(t)-normal*.127f;},normal,.017f,gold,Brass,6);
    for(float t:{0.f,1.f})m.ball(grip(t),{.233f,.185f,.18f},glaze,Ceramic,18,10);
    // 咖啡液面边缘的弯月面、浮沫与一圈细小气泡。
    m.tube(o+Y*2.26f,o+Y*2.37f,1.43f,1.442f,0x361607,Coffee,96);
    lathe(m,o,{
        {1.452f,2.405f,ink,Coffee},{1.427f,2.395f,0x80401c,Coffee},
        {1.399f,2.378f,0x57250c,Coffee},{1.364f,2.374f,0xc17b3e,Coffee}
    },96);
    unsigned rnd=187;
    auto rand01=[&](){rnd=rnd*1664525u+1013904223u;return float(rnd>>8)/16777216.f;};
    for(int i=0;i<215;i++){
        float a=TAU*rand01();
        float d=1.355f-rand01()*(.07f+.073f*(1.f+cosf(5*a))+.22f*std::max(0.f,sinf(a)));
        float r=.011f+.027f*rand01();
        V c=o+ry({0,2.374f,d},a);
        Color col=(i%7==0)?0xe3ac68:(i%3?0xb87439:0x834521);
        for(int j=0;j<6;j++)m.tri(c,c+ry({0,0,r},TAU*j/6),c+ry({0,0,r},TAU*(j+1)/6),col,Coffee);
    }
}

// 打开的老星图册。纸层根部的弧度随翻页高度增加，文字和星轨贴着曲面。
inline void atlas(Mesh& m) {
    constexpr Color leather=0x702b21, page=0xf2d9a0, red=0x9d261f;
    auto p=[&](float x,float z,float layer=1.f){
        float u=fabsf(x)/4.52f;
        float curve=(1-expf(-u*6))*(1.32f-.88f*u)+.02f*sinf(z*1.7f+5*u);
        return book.p(x,.178f+layer*(.407f+curve)+.012f*layer*sinf(4*x+z),z);
    };
    m.box(book.p(0,.089f,0),{9.38f,.178f,5.75f},leather,Plain,book.yaw);
    for(float side:{-1.f,1.f}){
        m.box(book.p(0,.111f,side*2.88f),{9.31f,.024f,.008f},gold,Brass,book.yaw);
        for(float x:{-4.42f,4.42f})
            m.box(book.p(x,.094f,side*2.887f),{.25f,.185f,.034f},bronze,Brass,book.yaw);
        for(int k=0;k<22;k++){
            float lo=k/22.f,hi=(k+1)/22.f;
            float v=2.731f+.016f*sinf(k*3.621f),edge=4.52f+.023f*sinf(k*2.135f);
            Color paper=k%3==0?0xc79d61:0xd5b278;
            for(int i=0;i<64;i++){
                float x=side*i*edge/64,y=side*(i+1)*edge/64;
                for(float z:{-v,v}){
                    Knot a{p(x,z,lo),book.vec(0,0,z/v)},b{p(y,z,lo),a.n},c{p(y,z,hi),a.n},d{p(x,z,hi),a.n};
                    panel(m,a,b,c,d,paper,Paper);
                }
                if(k==21) {
                    V n=unit(cross(p(x,.02f)-p(x,0),p(x+.002f,0)-p(x,0)));
                    V nn=unit(cross(p(y,.02f)-p(y,0),p(y+.002f,0)-p(y,0)));
                    for(int j=0;j<12;j++){
                        float a=v*(j/6.f-1),b=v*((j+1)/6.f-1);
                        panel(m,{p(x,a),n},{p(y,a),nn},{p(y,b),nn},{p(x,b),n},i<3?0xd1b379:page,Paper);
                    }
                }
            }
            float x=side*edge;
            V n=book.vec(side,0,0);
            panel(m,{p(x,-v,lo),n},{p(x,v,lo),n},{p(x,v,hi),n},{p(x,-v,hi),n},paper,Paper);
        }
    }
    auto mark=[&](float x,float z,float w,float h,Color color){
        int count=1+int(w*9);
        for(int i=0;i<count;i++){
            float a=x+w*i/count,b=x+w*(i+1)/count;
            V offset=Y*.010f;
            m.quad(p(a,z)+offset,p(a,z+h)+offset,p(b,z+h)+offset,p(b,z)+offset,color,Plain);
        }
    };
    unsigned seed=2026;
    auto random01=[&](){seed=seed*1664525u+1013904223u;return float(seed>>8)/16777216.f;};
    auto prose=[&](float x,float z,float width,int rows) {
        for(int i=0;i<rows;i++) {
            float left=x;
            float end=x+width*(i==rows-1?.66f:1.f);
            while(left<end-.06f){
                int word=2+int(8*random01());
                for(int k=0;k<word && left<end-.06f;k++){
                    float sw=.026f+random01()*.024f;
                    float ascender=.023f+random01()*.024f;
                    mark(left,z+i*.119f-ascender,sw,ascender,(k+3*i)%4?ink:0x75553e);
                    left+=sw+.008f+random01()*.007f;
                }
                left+=.049f;
            }
        }
    };
    for(float x:{-4.19f,.41f}){
        mark(x,-2.37f,3.77f,.028f,red);mark(x,-2.31f,3.77f,.009f,red);
        mark(x,2.36f,3.77f,.015f,red);
    }
    // 书名 ORBIS 与双栏的铜版文字。
    constexpr unsigned letters[5][7]={
        {14,17,17,17,17,17,14},{30,17,17,30,20,18,17},{30,17,17,30,17,17,30},
        {31,4,4,4,4,4,31},{15,16,16,14,1,1,30}
    };
    for(int k=0;k<5;k++)for(int i=0;i<7;i++)for(int j=0;j<5;j++)
        if(letters[k][i]&(16u>>j))mark(-3.17f+k*.367f+j*.051f,-2.09f+i*.061f,.055f,.062f,red);
    mark(-3.66f,-1.53f,2.70f,.019f,ink);
    prose(-4.13f,-1.34f,1.73f,17);prose(-2.22f,-1.34f,1.73f,17);
    prose(-4.13f,.86f,3.68f,12);
    prose(.55f,1.46f,3.55f,7);
    auto polar=[&](float a,float r){return p(2.29f+sinf(a)*r,-.46f+cosf(a)*r)+Y*.015f;};
    auto ring=[&](float r,float w,Color col){
        for(int i=0;i<120;i++){
            float a=TAU*i/120,b=TAU*(i+1)/120;
            m.quad(polar(a,r),polar(a,r+w),polar(b,r+w),polar(b,r),col,Plain);
        }
    };
    for(float r:{.16f,.39f,.57f,.78f,1.03f,1.33f,1.48f,1.65f})ring(r,.014f,ink);
    ring(1.69f,.025f,red);
    for(int i=0;i<72;i++){
        float a=TAU*i/72;
        float b=i%6?1.55f:1.38f;
        m.quad(polar(a,b),polar(a,1.64f),polar(a+.013f,1.64f),polar(a+.013f,b),ink,Plain);
    }
    for(int i=0;i<18;i++){
        float a=TAU*i/18;
        m.tri(polar(a-.13f,.124f),polar(a+.13f,.124f),polar(a,.292f),red,Plain);
    }
    int body=0;
    for(float r:{0.f,.39f,.57f,.78f,1.03f,1.33f}){
        float a=2.34f*body;
        V c=polar(a,r)+Y*.013f;
        float rad=(body==0?.118f:.048f+.006f*body);
        m.rod(c,c+Y*.005f,rad,body%3?ink:red,Plain,16);
        body++;
    }
    // 书脊上方夹进一根织带，沿装订内槽弯到桌面。
    auto ribbon=[&](float z,float dx){
        float x=.017f*sinf(z*4)+dx;
        if(z<2.73f)return p(x,z)+Y*.024f;
        float f=smooth(2.73f,3.085f,z);
        return book.p(x+.18f*f, .006f+(1-f)*(p(x,2.72f).y+.018f),z);
    };
    for(int j=0;j<53;j++){
        float a=-2.56f+j*.11f,b=a+.11f;
        for(int i=0;i<8;i++){
            float x=-.108f+i*.027f,y=x+.027f;
            m.quad(ribbon(a,x),ribbon(b,x),ribbon(b,y),ribbon(a,y),i==0||i==7?0xe2a657:0xad1723,Plain);
        }
    }
}

inline void pencil(Mesh& m) {
    // 六棱漆身保留一整个平面与桌面接触。
    const Frame pen{{-8.61f,.2325f,2.32f},-.36f};
    auto shaft=[&](float x){return pen.p(x,0,0);};
    auto edge=[&](int i){float theta=PI*i/3;return pen.vec(0,.263f*sinf(theta),.263f*cosf(theta));};
    for(int i=0;i<6;i++){
        V a=edge(i),b=edge(i+1),n=unit(a+b);
        m.quad(shaft(0)+a,shaft(6.31f)+a,shaft(6.31f)+b,shaft(0)+b,i%2?0xffad26:0xeca21c,Glass);
        m.rod(shaft(.04f)+a,shaft(6.27f)+a,.004f,0xa4551c,Plain,5);
        // 沿六个漆面裁出弧形削口。
        auto cone=[&](float t){return unit(a*(1-t)+b*t);};
        for(int j=0;j<12;j++){
            auto start=[&](float t){return shaft(6.31f)+a*(1-t)+b*t;};
            auto mid=[&](float t){return shaft(6.31f+.193f*sinf(PI*t))+cone(t)*(.263f-.042f*sinf(PI*t));};
            auto end=[&](float t){return shaft(7.27f)+.061f*cone(t);};
            float t=j/12.f,u=(j+1)/12.f;
            if(j>0)m.tri(start(t),mid(t),mid(u),0xf3a129,Glass);
            if(j<11)m.tri(start(t),mid(u),start(u),0xf3a129,Glass);
            m.quad(mid(t),end(t),end(u),mid(u),j%4?0xe4ae72:0xc98846,Plain);
        }
        m.rod(shaft(.16f)+n*.229f,shaft(5.92f)+n*.228f,.003f,0xdea130,Brass,4);
    }
    m.tube(shaft(7.261f),shaft(7.546f),.063f,.012f,0x383538,Metal,24);
    m.rod(shaft(-.59f),shaft(.025f),.224f,0xc5b99c,Metal,28);
    for(float x:{-.58f,-.52f,-.39f,-.31f,-.23f,-.15f,-.05f,.007f})
        m.torus(shaft(x),pen.vec(1,0,0),.219f,.013f,gold,Brass,28,6);
    m.rod(shaft(-1.055f),shaft(-.56f),.231f,0xc95f54,Plain,28);
    m.ball(shaft(-1.055f),{.068f,.225f,.225f},0xc95f54,Plain,24,12);
    // 漆身上的烫金星号与硬度标识。
    auto label=[&](float x,float z,float dx,float dz,Color color){
        m.box(pen.p(x,color==gold?.234f:.229f,z),{dx,.004f,dz},color,Plain,pen.yaw);
    };
    label(.68f,0,1.f,.187f,0x483229);
    constexpr unsigned stamp[2][5]={{7,1,7,4,7},{6,5,6,5,6}};
    for(int i=0;i<2;i++)for(int j=0;j<5;j++)for(int k=0;k<3;k++)
        if(stamp[i][j]&(4u>>k))label(.55f+i*.145f+k*.035f,(j-2)*.03f,.036f,.031f,gold);
    for(int i=0;i<4;i++) {
        float x=1.46f+i*.218f;
        m.quad(pen.p(x-.055f,.232f,0),pen.p(x,.232f,.058f),pen.p(x+.055f,.232f,0),pen.p(x,.232f,-.058f),ink);
    }
}
const V compass{6.89f,0,3.22f};
inline void compassCase(Mesh& m){
    V q=compass;
    lathe(m,q,{
        {.965f,0,patina,Brass},{1.02f,.073f,bronze,Brass},{1.036f,.131f,gold,Brass},
        {1.01f,.18f,bronze,Brass},{1.01f,.273f,patina,Brass},{1.03f,.317f,gold,Brass},
        {1.021f,.345f,gold,Brass},{.954f,.367f,bronze,Brass},{.91f,.366f,gold,Brass},
        {.871f,.327f,bronze,Brass},{.85f,.231f,patina,Brass}
    },72);
    m.rod(q+Y*.19f,q+Y*.233f,.86f,0xe6ce92,Paper,72);
    for(float r:{.59f,.69f,.803f})m.torus(q+Y*.237f,Y,r,.006f,ink,Plain,72,4);
    for(int i=0;i<72;i++){
        float t=i*TAU/72+.28f;
        V n=ry({0,0,1},t),v=cross(n,Y);
        m.beam(q+n*(i%3?.742f:.69f)+Y*.243f,q+n*.812f+Y*.243f,.013f,.005f,ink,Plain);
        if(i%9==0){
            float d=i%18?.443f:.572f;
            V a=q+Y*.244f,b=a+v*.071f+n*.112f,c=a+n*d,e=a-v*.071f+n*.112f;
            m.tri(a,b,c,i==36?0x962621:0x233643,Plain);
            m.tri(a,c,e,bronze,Brass);
        }
    }
    V n=ry({0,0,-1},.28f);
    m.rod(q+n*.99f+Y*.185f,q+n*1.25f+Y*.185f,.12f,bronze,Brass,18);
    m.torus(q+n*1.48f+Y*.163f,Y,.258f,.047f,gold,Brass,32,8);
    m.rod(q+Y*.239f,q+Y*.356f,.055f,bronze,Brass,18);
    m.ball(q+Y*.357f,{.073f,.048f,.073f},gold,Brass,18,8);
}
inline void compassNeedle(Mesh& m,const State& s) {
    float angle=.323f+.02f*sinf(s.t*1.73f)+s.wind*.48f*sinf(s.t*7.6f);
    // 在观测台完工前缓慢偏转，最短方向转过桌面的北极，红针最终指向观察者。
    float target=atan2f(s.eye.x-compass.x,s.eye.z-compass.z)+PI;
    angle+=smooth(.71f,1.f,s.build)*remainderf(target-angle,TAU);
    V q=compass+Y*.298f,n=ry({0,0,1},angle),v=cross(n,Y);
    for(float k:{1.f,-1.f}){
        V a=q+v*.079f,b=q+n*(k*.757f),c=q-v*.079f,d=q+Y*.039f;
        m.tri(a,b,d,k<0?0xb72319:0x183246,Glass);
        m.tri(c,d,b,k<0?0x801009:0x294557,Metal);
        m.tri(a,c,b,ink,Plain);
    }
}
} // namespace atelier
inline void props(Mesh& m) {
    atelier::bankersLamp(m);
    atelier::atlas(m);
    atelier::porcelain(m);
    atelier::pencil(m);
    atelier::compassCase(m);
}
inline void animateProps(Mesh& m,const State& s) {
    atelier::pull(m,s);
    atelier::compassNeedle(m,s);
}
