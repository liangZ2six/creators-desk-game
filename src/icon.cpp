// 在构建目录生成应用图标，图案沿用界面左上角的四芒星罗盘。
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <algorithm>
int main(int argc,char** argv){
    if(argc!=2)return 2;
    FILE* f=fopen(argv[1],"wbx");
    if(!f)return 1;
    auto wr=[&](uint32_t n,int count=4){
        for(int i=0;i<count;i++)fputc((n>>(8*i))&255,f);
    };
    wr(0,2);wr(1,2);wr(3,2);
    unsigned offset=54;
    for(int n:{32,64,128}){
        unsigned bytes=40+n*n*4+n*n/8;
        wr(n+n*256);wr(1,2);wr(32,2);wr(bytes);wr(offset);offset+=bytes;
    }
    for(int n:{32,64,128}){
        wr(40);wr(n);wr(n*2);wr(1,2);wr(32,2);
        for(int i=0;i<6;i++)wr(0);
        for(int j=0;j<n;j++)for(int i=0;i<n;i++){
            float x=(i+.5f)*2/n-1,y=(j+.5f)*2/n-1;
            float r=std::hypot(x,y),a=fabsf(x*.963f+y*.27f),b=fabsf(y*.963f-x*.27f);
            unsigned c=y>0?0x195557:0x13343a;
            if(fabsf(r-.64f)<.029f||fabsf(r-.87f)<.027f)c=0xebbf68;
            if(std::max(a,b)+std::min(a,b)*3.25f<.834f)c=x*y<0?0xfce8ae:0xdc8e3a;
            if(r<.139f)c=0x153033;
            if(r<.078f)c=0x8de5d6;
            wr((uint32_t(255*std::clamp((.98f-r)*n*.5f,0.f,1.f))<<24)|c);
        }
        for(int i=0;i<n*n/8;i++)fputc(0,f);
    }
    return fclose(f)!=0;
}
