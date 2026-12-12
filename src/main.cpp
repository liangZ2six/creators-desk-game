#include "hud.h"
#include "scene.h"
#include "sound.h"
#include <windowsx.h>
#include <chrono>
#include <io.h>
#include <fcntl.h>
#include <memory>
#include <cstdlib>

struct Desk {
    GPU gpu;
    Hud hud;
    Play g;
    Sound audio;
    Mesh actors;
    HWND hwnd=nullptr;
    bool full=false,drag=false;
    RECT prior{};
    int button=0,sx=0,sy=0,px=0,py=0;
    void init(HWND window,int width,int height){
        Mesh fixed;fixed.v.reserve(670000);desk::stage(fixed);
        hwnd=window;gpu.init(window,width,height,fixed);
        hud.fit(width,height);
        g.cam.update(float(width)/height);
        actors.v.reserve(152000);
    }
    void view(bool movie=false){
        desk::live(actors,g.s);
        gpu.draw(g,actors);
        hud.draw(gpu,g,movie);
    }
    void fullscreen(){
        if((full=!full)){
            GetWindowRect(hwnd,&prior);
            MONITORINFO info={};info.cbSize=sizeof(info);
            GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info);
            RECT m=info.rcMonitor;
            SetWindowLongPtrW(hwnd,GWL_STYLE,WS_POPUP|WS_VISIBLE);
            SetWindowPos(hwnd,HWND_TOP,m.left,m.top,m.right-m.left,m.bottom-m.top,SWP_FRAMECHANGED);
        }else{
            SetWindowLongPtrW(hwnd,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
            SetWindowPos(hwnd,HWND_TOP,prior.left,prior.top,prior.right-prior.left,prior.bottom-prior.top,SWP_FRAMECHANGED);
        }
    }
    void command(int id){
        if(id==9){g.help=!g.help;return;}
        if(g.help)return;
        if(id>=1&&id<=5)g.demo=false;
        if(id>=1&&id<=4)g.action(id);
        if(id==5){g.cam=Camera{};g.zoom=g.cam.range;g.cam.update(float(gpu.width)/gpu.height);}
        if(id==6){if(g.demo)g.demo=false;else g.reset(true);}
        if(id==7)g.s.paused=!g.s.paused;
        if(id==8)g.muted=!g.muted;
        if(id==10)fullscreen();
        if(id==11)g.hide=!g.hide;
        if(id==12)g.reset();
    }
    void key(int code){
        if(code==VK_ESCAPE){
            if(g.help)g.help=false;else if(g.hide)g.hide=false;else if(g.demo)g.demo=false;
            else if(full)fullscreen();return;
        }
        if(code>='1'&&code<='4')command(code-'0');
        switch(code){
            case VK_HOME:command(5);break;
            case 'D':command(6);break;
            case VK_SPACE:command(7);break;
            case 'M':command(8);break;
            case VK_F1:case VK_OEM_2:command(9);break;
            case 'F':case VK_F11:command(10);break;
            case 'H':command(11);break;
            case 'R':command(12);break;
        }
    }
    void pointer(UINT msg,int x,int y,int delta=0){
        int hit=hud.hit(x,y,g);
        hud.hot=hit;
        float u=float(x)/gpu.width,v=float(y)/gpu.height;
        auto& c=g.cam;
        if(msg==WM_MOUSEWHEEL){
            if(!g.help){
                g.demo=false;g.zoom=std::clamp(g.zoom*powf(.86f,delta/120.f),4.6f,34.f);
            }
        }else if(msg==WM_LBUTTONDBLCLK && !hit){
            V target=c.ground(u,v);
            if(length(target)<11){g.demo=false;c.at=target+V{0,.44f,0};g.zoom=7.6f;}
        }else if(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN){
            if(hit&&msg==WM_LBUTTONDOWN){command(hit);return;}
            if(g.help)return;
            SetCapture(hwnd);sx=px=x;sy=py=y;button=msg==WM_LBUTTONDOWN?1:2;drag=false;
        }else if(msg==WM_LBUTTONUP||msg==WM_RBUTTONUP){
            bool click=!drag&&button==1&&!hit;
            button=0;ReleaseCapture();
            if(click){
                g.demo=false;
                if(g.lampHit(u,v))command(1);else g.point(u,v,true);
            }
        }else if(msg==WM_MOUSEMOVE){
            if(button&&(abs(sx-x)+abs(sy-y)>3))drag=true;
            if(button&&drag){
                g.demo=false;
                if(button==1){
                    c.yaw-=(x-px)*.0055f;
                    c.elevation=std::clamp(c.elevation+(y-py)*.0043f,.19f,1.43f);
                }else{
                    V shift=c.ground(float(px)/gpu.width,float(py)/gpu.height)-c.ground(u,v);
                    c.at.x=std::clamp(c.at.x+shift.x,-8.f,8.f);c.at.z=std::clamp(c.at.z+shift.z,-5.f,5.f);
                }
                c.update(c.aspect);
            }else if(!hit&&!g.demo&&!g.s.paused)g.point(u,v);
            px=x;py=y;
        }
    }
};
static LRESULT CALLBACK dispatch(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
    auto* a=reinterpret_cast<Desk*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(msg==WM_GETMINMAXINFO){
        reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize={820,520};return 0;
    }
    if(!a)return DefWindowProcW(hwnd,msg,w,l);
    switch(msg){
        case WM_ERASEBKGND:return 1;
        case WM_KEYDOWN:if(!(l&(1<<30)))a->key(int(w));return 0;
        case WM_CAPTURECHANGED:a->button=0;return 0;
        case WM_SETCURSOR:if(LOWORD(l)==HTCLIENT){
            POINT pt={};GetCursorPos(&pt);ScreenToClient(hwnd,&pt);
            bool hit=a->hud.hot||a->g.lampHit(float(pt.x)/a->gpu.width,float(pt.y)/a->gpu.height);
            SetCursor(LoadCursorW(nullptr,hit?IDC_HAND:IDC_ARROW));return TRUE;
        }break;
        case WM_MOUSEWHEEL:a->pointer(msg,0,0,GET_WHEEL_DELTA_WPARAM(w));return 0;
        case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:
        case WM_LBUTTONDBLCLK:case WM_MOUSEMOVE:
            a->pointer(msg,GET_X_LPARAM(l),GET_Y_LPARAM(l));return 0;
    }
    return DefWindowProcW(hwnd,msg,w,l);
}
static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
static int playWindow(Desk& app,bool smoke){
    SetProcessDPIAware();
    HINSTANCE instance=GetModuleHandleW(nullptr);
    WNDCLASSW wc={};wc.style=CS_DBLCLKS;wc.lpfnWndProc=dispatch;wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"CreatorsDesk";
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    require(RegisterClassW(&wc)!=0,"class registration");
    RECT work={};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int w=smoke?960:std::min(1600,int((work.right-work.left)*.88));
    int h=std::min(w*9/16,int((work.bottom-work.top)*.84));
    RECT rect={0,0,w,h};AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
    HWND hwnd=CreateWindowW(wc.lpszClassName,L"造物主的桌面",WS_OVERLAPPEDWINDOW,
        (work.right+work.left-w)/2,(work.top+work.bottom-h)/2,rect.right-rect.left,rect.bottom-rect.top,
        nullptr,nullptr,instance,nullptr);
    require(hwnd!=nullptr,"window creation");
    app.init(hwnd,w,h);
    SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&app));
    if(smoke){
        auto key=[&](int code){SendMessageW(hwnd,WM_KEYDOWN,code,0);};
        auto click=[&](int x,int y){
            SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
            SendMessageW(hwnd,WM_LBUTTONUP,0,MAKELPARAM(x,y));};
        click(w/2,h/2);require(app.g.s.discoveries==1,"shadow input");
        click(int((app.hud.w*.5f-244)*app.hud.k),int((app.hud.h-65)*app.hud.k));
        require(!app.g.s.light,"lamp click");
        key('2');key('3');key('4');key('M');require(app.g.muted&&app.g.s.discoveries==5,"interventions");
        key(VK_SPACE);require(app.g.s.paused,"pause");key('R');key('D');
        require(app.g.demo&&app.g.s.discoveries==0,"demo reset");
        app.g.tick(.1f,float(w)/h);app.view();app.gpu.present();
        auto light=app.g.cam.project({-7.25f,4.38f,-3.25f});
        click(int(light.x*w),int(light.y*h));require(app.g.s.light&&!app.g.demo,"direct lamp hit");
        SendMessageW(hwnd,WM_MOUSEWHEEL,MAKEWPARAM(0,120),0);
        require(app.g.zoom<23.2f,"zoom input");
        key(VK_F1);app.gpu.resize(872,530);app.view();app.gpu.present();
        require(app.g.help,"help");
        DestroyWindow(hwnd);return 0;
    }
    ShowWindow(hwnd,SW_SHOW);app.audio.start();
    using Clock=std::chrono::steady_clock;
    auto prior=Clock::now();
    while(true){
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
            if(m.message==WM_QUIT)return 0;
            TranslateMessage(&m);DispatchMessageW(&m);
        }
        auto now=Clock::now();
        float dt=std::min(.08f,std::chrono::duration<float>(now-prior).count());prior=now;
        GetClientRect(hwnd,&rect);
        if(IsIconic(hwnd)||!rect.right||!rect.bottom){app.audio.update(app.g.s,true);WaitMessage();prior=Clock::now();continue;}
        app.gpu.resize(rect.right,rect.bottom);
        app.g.tick(dt,float(rect.right)/rect.bottom);
        app.audio.update(app.g.s,app.g.muted||app.g.help);
        app.view();app.gpu.present();
    }
}
static int checks(){
    Play g;
    g.cam.update(16.f/9);require(g.lampHit(358.f/1280,48.f/720),"lampshade upper edge");
    g.action(2);g.action(2);require(g.s.discoveries==1,"repeated discovery");
    g.s.paused=true;g.action(2);require(g.s.paused,"cooldown changed pause");g.tick(.7f,1.6f);require(!g.s.t,"pause");g.reset(true);
    Mesh a;desk::stage(a);require(a.v.size()>200000,"missing town");
    for(int i=0;i<1152;i++){
        g.tick(1.f/24,16.f/9);
        State&s=g.s;
        if(i==450)require(s.water>.93f,"river");
        if(i==590)require(s.wind>.99f,"wind");
        if(s.antTime>10.9f&&s.antTime<12.5f)require(length(s.bug-atelier::compass)>1.55f,"ant inside compass");
        if(i==766)require(s.ant>.99f,"ant");
        if(i==840)require(s.build>0&&s.build<1,"assembly");
        if(i==992)require(s.seen,"no contact");
        if(i%57==0){
            desk::live(a,s);
            for(auto& q:a.v)require(std::isfinite(dot(q.p,q.n)),"invalid geometry");
        }
        auto p=g.cam.project(g.cam.ground(.45f,.53f));
        require(fabsf(p.x-.45f)+fabsf(p.y-.53f)<.0001f,"camera roundtrip");
    }
    float oldWalk=g.s.walk[4];g.tick(.05f,1.7778f);
    require(g.s.walk[4]>oldWalk,"town did not resume");
    g.reset();require(!g.demo&&g.s.build==0&&!g.s.seen&&g.s.discoveries==0,"reset");
    puts("state, events, camera, geometry: OK");return 0;
}
int main(int argc,char**argv)try{
    if(argc==2&&!strcmp(argv[1],"--test"))return checks();
    auto ptr=std::make_unique<Desk>();Desk& app=*ptr;
    if(argc==1|| (argc==2&&!strcmp(argv[1],"--smoke")))return playWindow(app,argc==2);
    _setmode(_fileno(stdout),_O_BINARY);
    if(argc==2&&!strcmp(argv[1],"--music")){
        app.g.reset(true);
        short pcm[4000];
        for(int i=0;i<1152;i++){
            app.g.tick(1.f/24,16.f/9);app.audio.synth(app.g.s,pcm,2000);
            require(fwrite(pcm,sizeof(short),4000,stdout)==4000,"PCM");
        }
        return 0;
    }
    require(argc==8&&!strcmp(argv[1],"--render"),"--render w h first end step mode");
    auto number=[&](int i,int min,int max){
        char* tail=nullptr;long n=strtol(argv[i],&tail,10);
        require(tail!=argv[i]&&!*tail&&n>=min&&n<=max,"invalid argument");return int(n);
    };
    int w=number(2,400,3840),h=number(3,240,2160),start=number(4,0,1151);
    int stop=number(5,start+1,1152),step=number(6,1,1152),mode=number(7,0,3);
    app.init(nullptr,w,h);
    app.g.reset(mode!=2);
    app.g.hide=mode==3;
    for(int f=0;f<stop;f++){
        app.g.tick(1.f/24,float(w)/h);
        if(f<start||(f-start)%step)continue;
        app.view(mode==1);app.gpu.capture(stdout);
        if(f%120==0)fprintf(stderr,"%d / %d\n",f,stop);
    }
    return 0;
}catch(const std::exception& ex){
    if(argc==1)MessageBoxA(nullptr,ex.what(),"Creators Desk",MB_ICONERROR);
    else fprintf(stderr,"%s\n",ex.what());
    return 1;
}
