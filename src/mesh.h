#pragma once
#include "world.h"
inline void Mesh::face(V a,V b,V c,V na,V nb,V nc,Color col,Mat mat){
    unsigned packed=col|(unsigned(mat)<<24);
    v.push_back({a,na,packed});v.push_back({b,nb,packed});v.push_back({c,nc,packed});
}
inline void Mesh::tri(V a,V b,V c,Color col,Mat mat){
    V n=unit(cross(b-a,c-a));
    face(a,b,c,n,n,n,col,mat);
}
inline void Mesh::quad(V a,V b,V c,V d,Color col,Mat mat){
    tri(a,b,c,col,mat);tri(a,c,d,col,mat);
}
inline void prism(Mesh&m,V p,V x,V y,V z,Color c,Mat mat){
    for(int i=0;i<3;i++){
        m.quad(p+z-x-y,p+z+x-y,p+z+x+y,p+z-x+y,c,mat);
        m.quad(p-z+x-y,p-z-x-y,p-z-x+y,p-z+x+y,c,mat);
        V save=x;x=y;y=z;z=save;
    }
}
inline void Mesh::box(V p,V size,Color c,Mat mat,float yaw){
    prism(*this,p,ry({size.x*.5f,0,0},yaw),{0,size.y*.5f,0},ry({0,0,size.z*.5f},yaw),c,mat);
}
inline V perp(V axis){return unit(cross(fabsf(axis.y)>.998f?V{0,0,1}:V{0,1,0},axis));}
inline void Mesh::beam(V a,V b,float w,float h,Color col,Mat mat){
    V z=unit(b-a),x=perp(z);
    prism(*this,(a+b)*.5f,x*(w*.5f),cross(z,x)*(h*.5f),(b-a)*.5f,col,mat);
}
inline void Mesh::tube(V a,V b,float r,float s,Color col,Mat mat,int count,bool caps){
    V axis=unit(b-a),x=perp(axis),y=cross(axis,x);
    V l=x;
    float k=(r-s)/std::max(.00001f,length(b-a));
    for(int i=1;i<=count;++i){
        float angle=TAU*i/count;
        V u=x*cosf(angle)+y*sinf(angle);
        V n=unit(l+axis*k),o=unit(u+axis*k);
        face(a+l*r,a+u*r,b+u*s,n,o,o,col,mat);
        face(a+l*r,b+u*s,b+l*s,n,o,n,col,mat);
        if(caps){
            if(r>0)face(a,a+u*r,a+l*r,-axis,-axis,-axis,col,mat);
            if(s>0)face(b,b+l*s,b+u*s,axis,axis,axis,col,mat);
        }
        l=u;
    }
}
inline void Mesh::rod(V a,V b,float r,Color c,Mat mat,int sides){tube(a,b,r,r,c,mat,sides);}
inline void Mesh::ball(V p,V r,Color col,Mat mat,int sides,int rings){
    auto pos=[=](V n){return p+V{n.x*r.x,n.y*r.y,n.z*r.z};};
    auto norm=[=](V n){return unit(V{n.x/std::max(r.x,.00001f),n.y/std::max(r.y,.00001f),n.z/std::max(r.z,.00001f)});};
    for(int j=0;j<rings;++j){
        float t=PI*j/rings-PI*.5f,b=t+PI/rings;
        V l{cosf(t),sinf(t),0},h{cosf(b),sinf(b),0};
        for(int i=1;i<=sides;++i){
            float a=TAU*i/sides,x=cosf(a),z=sinf(a);
            V u{x*cosf(t),sinf(t),z*cosf(t)},v1{x*cosf(b),sinf(b),z*cosf(b)};
            if(j)face(pos(l),pos(h),pos(u),norm(l),norm(h),norm(u),col,mat);
            if(j<rings-1)face(pos(h),pos(v1),pos(u),norm(h),norm(v1),norm(u),col,mat);
            l=u;h=v1;
        }
    }
}
inline void Mesh::torus(V p,V axis,float radius,float wire,Color c,Mat mat,int sides,int segments){
    axis=unit(axis);
    V x=perp(axis),y=cross(axis,x),l=x;
    for(int i=1;i<=sides;++i){
        float a=TAU*i/sides;
        V h=x*cosf(a)+y*sinf(a),a0=p+l*radius,a1=p+h*radius,kl=l,kh=h;
        for(int j=1;j<=segments;++j){
            float t=TAU*j/segments;
            V nl=l*cosf(t)+axis*sinf(t),nh=h*cosf(t)+axis*sinf(t);
            face(a0+kl*wire,a1+kh*wire,a1+nh*wire,kl,kh,nh,c,mat);
            face(a0+kl*wire,a1+nh*wire,a0+nl*wire,kl,nh,nl,c,mat);
            kl=nl;kh=nh;
        }
        l=h;
    }
}
