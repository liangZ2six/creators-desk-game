#pragma once
#include "gpu.h"
#include <map>
#include <cwchar>
struct Hud {
    using Rect=D2D1_RECT_F;
    using Point=D2D1_POINT_2F;
    using Brush=ComPtr<ID2D1SolidColorBrush>;
    static constexpr Color ivory=0xfff1cf, gold=0xf6c46e,ink=0x122125,accent=0x78e1d2;
    ID2D1RenderTarget* d=nullptr;
    IDWriteFactory* fonts=nullptr;
    Brush paint;
    std::map<int,ComPtr<IDWriteTextFormat>> sizes;
    float w=1440,h=810,k=1;
    int hot=0;
    void fit(int x,int y){
        k=std::min(x/1440.f,y/810.f);
        w=x/k;h=y/k;
    }
    ID2D1SolidColorBrush* color(Color c,float a=1){
        paint->SetColor(D2D1::ColorF(c,a));return paint.Get();
    }
    void box(float x,float y,float dx,float dy,float r,Color c,float alpha=1,bool outline=false){
        D2D1_ROUNDED_RECT q={{x,y,x+dx,y+dy},r,r};
        if(outline)d->DrawRoundedRectangle(q,color(c,alpha),1.2f);
        else d->FillRoundedRectangle(q,color(c,alpha));
    }
    void line(float x,float y,float a,float b,Color c,float width=1.8f,float alpha=1){
        d->DrawLine({x,y},{a,b},color(c,alpha),width);
    }
    void circle(float x,float y,float r,Color c,bool fill=false,float alpha=1,float thick=1.8f){
        D2D1_ELLIPSE q={{x,y},r,r};
        if(fill)d->FillEllipse(q,color(c,alpha));else d->DrawEllipse(q,color(c,alpha),thick);
    }
    void text(const wchar_t* str,float x,float y,float width,int sz,Color c=ivory,
              bool center=false,bool serif=false,float opacity=1){
        int key=sz+(center?100:0)+(serif?200:0);
        auto& fmt=sizes[key];
        if(!fmt){
            ok(fonts->CreateTextFormat(serif?L"SimSun":L"Microsoft YaHei",nullptr,
                serif?DWRITE_FONT_WEIGHT_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL,float(sz),L"zh-CN",&fmt),"font");
            fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            fmt->SetTextAlignment(center?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        Rect r={x,y-sz,x+width,y+sz};
        d->DrawText(str,UINT32(wcslen(str)),fmt.Get(),r,color(c,opacity));
    }
    void fade(float from,float to){
        D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(0x060e13,.8f)},{1,D2D1::ColorF(0x060e13,0.f)}};
        ComPtr<ID2D1GradientStopCollection> gradient;
        ok(d->CreateGradientStopCollection(stops,2,&gradient),"stops");
        ComPtr<ID2D1LinearGradientBrush> b;
        ok(d->CreateLinearGradientBrush({{0,from},{0,to}},gradient.Get(),&b),"gradient");
        d->FillRectangle({0,std::min(from,to),w,std::max(from,to)},b.Get());
    }
    // 面板绘制和鼠标命中使用同一组逻辑坐标。
    int hit(float px,float py,const Play& g)const{
        float x=px/k,y=py/k;
        if(g.help)return 9;
        if(g.hide)return 0;
        if(y>=24&&y<=74){
            if(x>=w-405&&x<w-268)return 6;
            for(int i=0;i<4;i++)if(fabsf(x-(w-226+i*57))<25)return i+7;
        }
        if(y>h-103&&y<h-28){
            for(int i=0;i<4;i++)if(fabsf(x-(w*.5f-244+i*138))<=67)return i+1;
            if(fabsf(x-w*.5f-290)<40)return 5;
        }
        return 0;
    }
    void icon(int id,float x,float y,Color c,const Play& g){
        auto l=[&](float a,float b,float u,float v){line(x+a,y+b,x+u,y+v,c,2.f);};
        if(id==1){
            circle(x,y,6.6f,c);
            for(int j=0;j<8;j++){
                float a=j*PI/4,b=cosf(a),v=sinf(a);l(10*b,10*v,14*b,14*v);
            }
        }else if(id==2){
            for(int j=0;j<30;j++){
                auto p=[](float t){return V{9*sinf(t)*(1-.43f*cosf(t)),1-12*cosf(t),0};};
                V a=p(j*TAU/30),b=p((j+1)*TAU/30);l(a.x,a.y,b.x,b.y);
            }
            l(-4,3,-1,6);
        }else if(id==3){
            l(-13,-5,2,-5);l(-11,1,9,1);l(-7,7,4,7);
            for(int j=0;j<10;j++){
                float t=j*PI/10,a=t+PI/10;
                l(2+3*sinf(t),-8+3*cosf(t),2+3*sinf(a),-8+3*cosf(a));
                l(9+4*sinf(t),-3+4*cosf(t),9+4*sinf(a),-3+4*cosf(a));
            }
        }else if(id==4){
            circle(x,y-7,3.6f,c,true);circle(x,y,3.2f,c,true);circle(x,y+7,4.6f,c,true);
            for(int a:{1,-1}){for(int b:{-1,0,1}){l(2*a,b*3,8*a,b*5);l(8*a,b*5,12*a,b*9+1);}l(1*a,-8,6*a,-13);}
        }else if(id==5){
            circle(x,y,9,c);circle(x,y,2,c,true);l(-13,0,-6,0);l(0,-13,0,-6);l(13,0,6,0);l(0,13,0,6);
        }else if(id==6||id==7){
            if((id==7&&!g.s.paused)||(id==6&&g.demo)){
                box(x-6,y-8,4,16,1,c);box(x+2,y-8,4,16,1,c);
            }else{l(-5,-8,-5,8);l(-5,8,8,0);l(8,0,-5,-8);}
        }else if(id==8){
            l(-10,-3,-5,-3);l(-10,3,-5,3);l(-10,-3,-10,3);l(-5,3,1,9);l(-5,-3,1,-9);l(1,-9,1,9);
            if(g.muted){l(5,-4,12,4);l(5,4,12,-4);}else{l(5,-4,7,0);l(7,0,5,4);l(9,-7,12,0);l(12,0,9,7);}
        }else if(id==9){circle(x,y,10,c);text(L"?",x-11,y-1,22,15,c,true);}
        else if(id==10)for(int a:{1,-1})for(int b:{1,-1}){l(4*a,9*b,10*a,9*b);l(10*a,9*b,10*a,3*b);}
    }
    void narrative(const Play& g){
        float t=g.s.t;
        bool tall=h>w;
        fade(h,h-(tall?670:181));
        const wchar_t* line1=L"";
        if(t<5.7f)line1=L"你开了一盏灯。小镇迎来了清晨。";
        else if(t<12.5f)line1=L"一片没有云的影子，正从人群头顶移过。";
        else if(t<20.6f)line1=L"你只倒了一点水。河面却越过了桥。";
        else if(t<26.3f)line1=L"一次呼吸，足够让整座小镇起风。";
        else if(t<33.8f)line1=L"在他们的传说里，巨兽有六条腿。";
        else if(t<38.2f)line1=L"入夜，他们把望远镜架到了广场上。";
        else if(t<42.5f)line1=L"我以为，他们在看星星。";
        else line1=L"直到我换了个位置。";
        text(line1,0,h-(tall?397:66),w,tall?51:32,ivory,true,true);
    }
    void draw(GPU& gpu,const Play& g,bool movie=false){
        fit(gpu.width,gpu.height);
        d=gpu.canvas.Get();fonts=gpu.fonts.Get();
        d->BeginDraw();d->SetTransform(D2D1::Matrix3x2F::Scale(k,k));
        ok(d->CreateSolidColorBrush(D2D1::ColorF(0xffffff),&paint),"paint");
        d->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        if(movie){
            narrative(g);
            if(g.s.t<4.6f||g.s.t>44.2f){
                fade(0,h>w?455:144);
                if(h>w)text(L"造物主的桌面",0,266,w,79,ivory,true,true);
                else text(L"造物主的桌面",39,49,386,34,ivory,false,true);
            }
            float end=1-envelope(g.s.t,0,.5f,47,48);
            if(end>0)box(0,0,w,h,0,0x05080b,end);
        }else if(!g.hide){
            fade(0,151);fade(h,h-154);
            float cx=w*.5f;
            circle(57,51,19,gold,false,.85f,1.3f);
            for(int i=0;i<4;i++){
                float a=i*PI*.5f+.29f;V p{cosf(a),sinf(a),0},q{-p.y,p.x,0};
                for(int j:{1,-1})line(57+p.x*23,51+p.y*23,57+q.x*j*4,51+q.y*j*4,gold,1.5f);
            }
            circle(57,51,3,gold,true);
            text(L"造物主的桌面",91,50,282,35,ivory,false,true);
            box(w-405,25,137,48,24,g.demo?gold:ink,.86f);
            box(w-405,25,137,48,24,gold,hot==6?1.f:.55f,true);
            icon(6,w-377,49,g.demo?ink:gold,g);
            text(g.demo?L"接管镜头":L"自动演示",w-356,49,92,18,g.demo?ink:ivory);
            for(int i=0;i<4;i++){
                float x=w-226+i*57;
                circle(x,49,23,hot==i+7?0x425454:ink,true,.86f);
                circle(x,49,23,hot==i+7?gold:ivory,false,.28f,1);
                icon(i+7,x,49,ivory,g);
            }
            if(g.demo){box(0,0,w*g.s.t/demoDuration,3,0,gold);text(L"自动演示中    ·    拖动画面接管",0,48,w,17,ivory,true);}
            else{
                box(cx-148,28,296,41,21,ink,.79f);
                if(g.s.seen)text(L"观测对象     ·     屏幕前的你",cx-146,48,292,18,accent,true);
                else if(g.s.build>0){
                    wchar_t b[80];swprintf(b,80,L"望远镜建造中    %d%%",int(g.s.build*100));
                    text(g.s.build>=1?L"正在寻找影子的主人":b,cx-146,48,292,18,gold,true);
                }else{
                    text(g.s.discoveries>=3?L"等待广场恢复平静":L"让小镇记录三种异象",cx-129,48,204,17,ivory);
                    for(int i=0;i<3;i++)circle(cx+65+i*25,48,6,gold,g.s.discoveries>i);
                }
            }
            bool note=g.messageAge<4.8f&&g.last>0;
            const wchar_t* messages[]={L"",g.s.light?L"台灯亮了。小镇迎来了清晨。":L"太阳落下了。窗户里亮起了灯。",L"河水漫过石桥。居民抓住了救生圈。",L"风越过屋顶，吹动了整座小镇。",L"巨兽正在过境。快看河边的小人。",L"影子里的人停下了脚步，抬头望向你。",L"他们开始在广场上建造一架望远镜。",L"镜头转向了你。拖动桌面，试着躲开它。"};
            const wchar_t* hint=g.s.paused?L"时间已暂停    ·    空格继续":note?messages[g.last]:L"拖动旋转   ·   滚轮缩放   ·   右键平移   ·   点击小镇投下影子";
            box(cx-257,h-157,514,37,19,ink,.76f);
            text(hint,cx-255,h-139,510,17,note?gold:ivory,true);
            box(cx-334,h-106,668,82,27,0x0e191c,.92f);
            box(cx-334,h-106,668,82,27,0xe5ca90,.49f,true);
            const wchar_t* names[]={g.s.light?L"关灯":L"开灯",L"倒水",L"吹风",L"蚂蚁"};
            float bars[]={0,1-g.s.pourTime/12,1-g.s.windTime/9,1-g.s.antTime/13};
            for(int i=0;i<4;i++){
                float x=cx-244+i*138;
                bool on=i==0?g.s.light:bars[i]>0;
                if(hot==i+1||on)box(x-64,h-96,128,62,18,hot==i+1?0x486057:0x304340,.92f);
                icon(i+1,x-39,h-65,on?gold:ivory,g);
                text(names[i],x-14,h-66,57,21,on?gold:ivory);
                wchar_t key[]={wchar_t(L'1'+i),0};text(key,x+35,h-74,17,13,gold);
                if(bars[i]>0)box(x-46,h-41,92*bars[i],2,1,accent);
            }
            line(cx+245,h-85,cx+245,h-45,ivory,1,.32f);
            icon(5,cx+290,h-65,hot==5?gold:ivory,g);
            if(hot>=5&&hot!=6){
                const wchar_t* tips[]={L"视角复位",L"",L"暂停 / 继续",L"切换声音",L"操作指南",L"切换全屏"};
                float a=hot==5?cx+290:std::min(w-87,w-226.f+(hot-7)*57);
                float b=hot==5?h-139:104;
                box(a-68,b-18,136,36,16,ink,.93f);text(tips[hot-5],a-68,b,136,16,ivory,true);
            }
        }
        if(g.help&&!movie){
            box(0,0,w,h,0,0x06131a,.53f);
            float x=w*.5f-278,y=h*.5f-203;
            box(x,y,556,406,21,0x102327,.97f);box(x,y,556,406,21,gold,.52f,true);
            text(L"书桌观察指南",x+42,y+54,456,33,gold,false,true);
            const wchar_t* lines[]={L"移动鼠标投下影子，点击绿灯罩开关台灯。",L"左键旋转，右键平移，滚轮缩放。双击靠近。",L"1 台灯      2 倒水      3 吹风      4 蚂蚁",L"他们见过三种异象后，会在广场上动工。",L"空格暂停    M 静音    F 全屏    H 隐藏界面",L"R 重来    D 自动演示    Home 视角复位"};
            for(int i=0;i<6;i++)text(lines[i],x+42,y+113+i*38,489,19,ivory);
            text(L"点击任意位置返回",x,y+362,556,17,accent,true);
        }
        paint.Reset();ok(d->EndDraw(),"draw UI");
    }
};
