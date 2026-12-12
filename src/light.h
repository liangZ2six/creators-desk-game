#pragma once
// 颜色输入为 sRGB。先在线性空间计算，再由成像通道完成景深、泛光和曝光。
static const char *lighting=R"desk(
cbuffer View:register(b0){
    float4 eyeTime, axisX, axisY, forward, lamp, lightX, lightY, lightZ;
    float4 frame, mouse, events, details, steam;
};
struct Data{float3 p:POSITION;float3 n:NORMAL;uint color:COLOR;};
struct Out{float4 p:SV_Position;float3 w:TEXCOORD0;float3 n:TEXCOORD1;nointerpolation uint c:COLOR;};
float3 shadowPoint(float3 p){
    return float3(dot(p,lightX.xyz)/14.,dot(p,lightY.xyz)/14.,.5-dot(p,lightZ.xyz)/42.);
}
float4 depthVS(Data a):SV_Position{
    if(dot(a.p.xz,a.p.xz)>240 && (a.color>>24)!=3)return float4(2,2,2,1);
    return float4(shadowPoint(a.p),1);
}
Out mainVS(Data a){
    Out o;
    float3 d=a.p-eyeTime.xyz;
    float z=dot(d,forward.xyz);
    o.p=float4(dot(d,axisX.xyz)*axisX.w,dot(d,axisY.xyz)*axisY.w,z*.999999-.06,z);
    o.w=a.p;o.n=a.n;o.c=a.color;
    return o;
}
float hash(float2 p){
    float3 q=frac(p.xyx*float3(.1031,.1030,.0973));
    q+=dot(q,q.yzx+33.33);
    return frac((q.x+q.y)*q.z);
}
float noise(float2 p){
    float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
}
float ridge(float t){return exp(-t*t);}
float3 baseWood(float2 p){
    p*=float2(.9,1.6);
    float deck=floor(p.y*.29);
    float seam=abs(frac(p.y*.29)-.5);
    float b=hash(deck.xx);
    p.x+=b*52;
    float2 knot=float2(frac(p.x*.06)-.5,frac(p.y*.29)-.5)*float2(6,2);
    float g=exp(-dot(knot,knot)*3.);
    float h=noise(p*float2(.21,.53))+.09*noise(p*float2(1.,6.));
    p.y+=h*.38+.024*sin(p.x*1.8)+knot.y*g*.73;
    float f=noise(p*float2(.26,10.))*.53+noise(p*float2(1.,26.))*.32+noise(p*float2(4.,62.))*.15;
    float v=.27+.57*f+.13*h-.23*g+.10*b;
    v*=1-.36*smoothstep(.496,.50,seam);
    float grain=sin(p.y*61.+h*15+b*41);
    v+=grain*.031+noise(p*82)*.048;
    return lerp(float3(.031,.010,.005),float3(.52,.208,.084),saturate(v*v));
}
Texture2D<float> shadowMap:register(t0);
SamplerComparisonState softPCF:register(s0);
float shadowLight(float3 p,float3 n) {
    float3 q=shadowPoint(p+n*.013);
    float2 uv=.5+q.xy*float2(.5,-.5);
    if(max(abs(q.x),abs(q.y))>.995)return 1;
    float s=0;
    [unroll] for(int i=0;i<9;i++){
        float a=2.4*i;
        s+=shadowMap.SampleCmpLevelZero(softPCF,uv+float2(cos(a),sin(a))*sqrt(i)*.00050,q.z-.00034);
    }
    return s/9.;
}
float3 highlight(float3 n,float3 v,float3 l,float rough,float3 tint) {
    float3 h=normalize(v+l);
    float nh=saturate(dot(n,h)),nv=saturate(dot(n,v)),nl=saturate(dot(n,l));
    float a=rough*rough;
    float a2=a*a,div=nh*nh*(a2-1)+1;
    float3 f=tint+(1-tint)*pow(1-saturate(dot(v,h)),5);
    float g=lerp(nv,1.,a*.5)*lerp(nl,1.,a*.5);
    return min(13.,a2*f*nl/(12.57*max(.000001,g*div*div)));
}
float3 iceStripe(float3 n,float t,float h){
    return float3(.63,.92,1)*(.73*ridge((n.x+.55)*11)+.31*ridge((n.z-.73)*14))*(.67+.33*sin(20*h+38*t));
}
float4 mainPS(Out o):SV_Target{
    float t=eyeTime.w,sun=lamp.w;
    uint m=o.c>>24;
    float3 p=o.w,n=normalize(o.n+1e-8),v=normalize(eyeTime.xyz-p);
    if(m!=3 && dot(p.xz,p.xz)>240 && dot(p.xz,eyeTime.xz)>0)discard;
    if(dot(n,v)<0)n=-n;
    float3 rgb=float3((o.c>>16)&255,(o.c>>8)&255,o.c&255)/255.;
    float3 alb=pow(rgb,2.2);
    float rough=.61,metal=0,glaze=0;
    float fleck=noise((p.xy+p.zy*.73)*122.);
    if(m==3||m==13){
        float2 a=p.xz+p.y;
        alb=baseWood(a)*(m==3?1.:.38);
        rough=.49+.06*fleck;
        n=normalize(n+float3(.011*(fleck-.5),0,.045*(noise(a*float2(2.7,67.))-.5)));
    }
    if(m==1||m==11){metal=.82;rough=(m==1?.257:.34)+.055*fleck;}
    if(m==2||m==9||m==12){rough=m==9?.27:.18;glaze=1.;}
    if(m==8)alb*=.91+.15*fleck;
    if(m==10)alb*=.88+.22*fleck;
    float3 l=lightZ.xyz;
    float3 toLamp=lamp.xyz-p;
    float dist=length(toLamp);
    float3 local=toLamp/max(.001,dist);
    float3 reflection=reflect(-v,n);
    float3 sky=lerp(float3(.111,.13,.20),float3(.62,.84,1.),saturate(n.y*.5+.5));
    float occlusion=shadowLight(p,n);
    float night=1-sun;
    float3 fill=sky*lerp(float3(.095,.176,.355),float3(.42,.50,.67),sun);
    fill+=float3(.125,.052,.026)*sun*(1-n.y);
    float3 sunColor=lerp(float3(.18,.28,.52),float3(1.54,1.17,.79),sun);
    float diffuse=saturate(dot(l,n));
    float3 direct=sunColor*diffuse*occlusion;
    float3 bulb=float3(1.,.54,.17)*sun*min(3.4,35./(6.+dist*dist))*smoothstep(-.1,.65,local.y);
    direct+=bulb*saturate(dot(n,local))*(.19+.81*occlusion);
    float3 f0=lerp(float3(.04,.04,.04),alb,metal);
    float3 spec=highlight(n,v,l,rough,f0)*sunColor*occlusion;
    spec+=highlight(n,v,local,rough,f0)*bulb*(.2+.8*occlusion);
    float3 env=lerp(float3(.075,.036,.024),float3(.32,.57,.9),saturate(.5+reflection.y*.5));
    env+=float3(1,.84,.58)*1.65*ridge((reflection.x+.58)*12)*saturate(reflection.y+.28);
    env+=float3(1,.93,.75)*1.1*ridge((reflection.y-.18)*38);
    float fres=pow(saturate(1-dot(n,v)),4.);
    float3 c=alb*(fill+direct)*(1.-metal*.91);
    c+=spec+env*(f0+fres*.5)*(.12+.55*metal+.39*glaze)*(.35+sun*.65);
    if(m==10)c+=alb*(.13+.32*sun)*saturate(-dot(l,n));
    if(m==2 && p.x<-4.8 && p.y>3.35)c+=float3(.003,.129,.052)*sun*(.43+abs(n.y));
    if(m==4)c+=alb*float3(1,.76,.39)*(.23+night*(2.5+1.22*noise(floor(p.xz*2))));
    if(m==5)c+=alb*(.05+sun*6.);
    if(m==6)c+=alb*2.7;
    if(m==14)c=alb*(1.1+sun*1.4);
    if(m==7||m==12){
        float2 q=p.xz;
        float waves=noise(q*float2(8.,23.)+float2(t*1.7,-t*1.6))+.5*noise(q*float2(16.,45.)+t);
        float z=sin(11*q.y+waves*2+t*2);
        float ring=length(q-float2(3.42,1.77));
        float wave=sin(19*ring-t*12)*events.x*exp(-.39*ring);
        n=normalize(n+float3(.12*(waves-.75),0,.13*z+.15*wave));
        float3 envL=reflect(-v,n);
        float shine=pow(saturate(dot(envL,l)),60.);
        float glimmer=ridge((waves-.54)*21)*smoothstep(.45,.96,noise(q*4+t));
        if(m==7){
            c=lerp(float3(.009,.10,.103),float3(.054,.445,.438),waves*.45+.33*occlusion);
            c*=float3(.53,.72,1.)*(.47+.73*sun);
            c+=float3(.33,.69,.68)*(.11*wave+.22*glimmer+fres*.45);
            c+=float3(.35,.72,.72)*events.x*ridge((ring-frac(t*1.17)*2)*17);
        }
        c+=float3(1,.76,.38)*(.9*shine+glimmer*.18)*(.43+sun*1.15);
    }
    if(m==7&&p.y>.657){
        c=lerp(float3(.025,.194,.254),float3(.36,.86,.93),pow(1-saturate(dot(v,n)),2));
        c+=iceStripe(n,t,p.y);
    }
    float2 d=p.xz-mouse.xy;
    float shade=(1-smoothstep(.49,1.32,length(d*float2(.77,1))))*mouse.z;
    c*=1-shade*.76;
    float edge=length(d)-mouse.w;
    c+=float3(1.,.63,.21)*ridge(edge*38)*saturate(1-mouse.w*.5)*step(.04,mouse.w);
    if(m==2&&p.z<-18.)c=float3(.27,.48,.63)*(.25+.98*sun);
    float fog=smoothstep(3.,22.,-p.z)*.43;
    c=lerp(c,float3(.056,.059,.069)*(.36+sun*.8),fog);
    return float4(min(c,22),1);
}
float4 imageVS(uint i:SV_VertexID):SV_Position{
    return float4(i==2?3:-1,i==1?3:-1,0,1);
}
Texture2D<float4> scene:register(t1);
Texture2D<float> depth:register(t2);
SamplerState linearClamp:register(s1);
float linearZ(float2 uv){return .06/max(.00001,.999999-depth.SampleLevel(linearClamp,uv,0));}
float4 imagePS(float4 p:SV_Position):SV_Target{

    float2 uv=p.xy*frame.xy;
    float z=linearZ(uv);
    float diff=abs(z-forward.w);
    float blur=smoothstep(.112,.52,diff/forward.w)*3.7+log2(frame.w);
    float3 col=scene.SampleLevel(linearClamp,uv,blur).rgb;
    float ao=0.,den=0;
    [unroll]for(int j=0;j<12;j++){
        float a=2.4*j;
        float2 ds=float2(cos(a),sin(a))*(.0013+j*.0011)*float2(frame.z,1.);
        float delta=z-linearZ(uv+ds);
        ao+=smoothstep(.012,.13,delta)*(1-smoothstep(.25,.69,abs(delta)));
        den+=1;
    }
    col*=1-.72*ao/den;
    float2 q=(uv-.5)*2;
    float3 haze=0;
    [unroll]for(int i=0;i<4;i++){
        float3 g=scene.SampleLevel(linearClamp,uv,i+2.6).rgb;
        haze+=g*.036+max(g-.66,0)*.067;
    }
    float2 lampPos=details.xy;
    float2 flare=(uv-lampPos)*float2(1./frame.z,1);
    haze+=lamp.w*float3(1.,.51,.13)*(.043*exp(-dot(flare,flare)*18)+.052*exp(-length(flare)*22));
    col=(col*.77+haze)*(1-.295*dot(q,q));
    col*=float3(1.12,1.022,.99);
    if(z>forward.w*1.3)col*=1-.37*smoothstep(1.3,1.8,z/forward.w);
    col=saturate((col*(2.51*col+.03))/(col*(2.43*col+.59)+.14));
    float2 ste=(uv-steam.xy)*float2(1./frame.z,1)*max(1.,steam.z)*.55;
    if(ste.y<0&&ste.y>-2.1&&abs(ste.x)<1.7&&steam.z>0&&z>steam.z-1.8){
        float mist=noise(float2(ste.x*5,ste.y*2.6+eyeTime.w*1.07));
        float shift=.23*sin(ste.y*3+mist*3+eyeTime.w*.87)+events.y*abs(ste.y)*.6;
        float hazeSteam=ridge((ste.x-shift)*1.58)*smoothstep(-2.1,-.5,ste.y)*smoothstep(0,-.35,ste.y);
        col+=hazeSteam*(.018+.165*pow(mist,2));
    }
    float grain=hash(p.xy+frac(eyeTime.w)*13)-.5;
    return float4(pow(col,.45455)+.012*grain,1);
}
)desk";
