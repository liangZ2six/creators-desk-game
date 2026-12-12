#pragma once
// 声音运行在独立的 waveOut 队列中，离线演示与实时播放共享同一套合成器。
#include "world.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <mutex>
#include <thread>
#include <atomic>

class Sound {
    static constexpr int rate = 48000, block = 960;
    static constexpr int tableSize = 4096;
    std::array<float,tableSize+1> table{};
    struct Voice {
        float phase=0, step=0, bend=0, pitchDecay=1, volume=0, decay=1;
        float left=0, right=0, attack=0, rise=0;
        int delay=0;
    };
    std::array<Voice,96> voices{};
    uint32_t seed=0x762AC51u;
    uint64_t clock=0;
    State last{};
    bool playing=false;
    float fade=0, water=0, wind=0, sun=0, ant=0, motor=0;
    float fast=0, slow=0, bass=0, air=0, rumble=0, click=0;
    int bubble=0, foot=0, gearHold=0;

    // 四条不同长度的交叉反馈延时线模拟木桌旁的反射。
    struct Line {
        std::vector<float> data;
        size_t i=0;
        float avg=0;
        explicit Line(int n):data(n){}
        float read(){avg+=.46f*(data[i]-avg);return avg;}
        void write(float v){data[i]=v;if(++i==data.size())i=0;}
    };
    Line a{2087}, b{2837}, c{3701}, d{5051};

    float noise(){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return float(seed>>8)*(1.f/8388608.f)-1;
    }
    float sine(float phase)const{
        int i=int(phase);
        return table[i]+(phase-i)*(table[i+1]-table[i]);
    }
    float wave(float hz)const{
        return table[(uint64_t(clock*double(hz)*(double(tableSize)/rate)))&(tableSize-1)];
    }
    static float pitch(int note){return 440.f*std::exp2((note-69)/12.f);}
    // life 为振幅衰减到 1/e 所需的秒数，bend 是起音相对稳态的音高差。
    void tone(float hz,float level,float life,float pan,float delay=0,
              float attack=.003f,float bend=0){
        Voice* slot=&voices[0];
        for(auto& v:voices){
            if(v.volume<.00008f){slot=&v;break;}
            if(v.volume<slot->volume)slot=&v;
        }
        auto& v=*slot;
        v={};
        v.step=hz*tableSize/rate;
        v.bend=bend*tableSize/rate;
        v.pitchDecay=std::exp(-2.f/(life*rate));
        v.volume=level;
        v.decay=std::exp(-1.f/(life*rate));
        v.left=std::sqrt(.5f-.47f*pan);
        v.right=std::sqrt(.5f+.47f*pan);
        v.rise=1.f/(attack*rate);
        v.delay=int(delay*rate);
    }
    void key(int note,float gain,float pan,float delay=0,bool bell=false){
        float f=pitch(note);
        tone(f,gain,bell?.61f:.79f,pan,delay,.006f,.4f);
        tone(f*2.003f,gain*.27f,.26f,pan,delay);
        tone(f*(bell?4.17f:3.012f),gain*(bell?.22f:.095f),.112f,pan,delay,.0015f);
        tone(f*1.0024f,gain*.21f,.91f,-pan,delay+.007f,.018f);
    }
    void music(){
        // 四十八小节的手摇八音盒。六拍一小节，旋律在第二轮回到高八度。
        constexpr int beat=18400;
        if(clock%beat!=0)return;
        int bar=int(clock/(6*beat)%48), k=bar%8, part=bar/8, step=int(clock/beat%6);
        static constexpr int chord[8][5]={
            {43,55,62,66,71}, {42,57,62,69,74}, {40,55,59,64,67}, {36,55,60,64,71},
            {45,57,60,64,67}, {35,55,59,62,67}, {36,55,60,64,67}, {38,57,62,66,69}
        };
        static constexpr int phrase[3][8][6]={
            {{71,0,74,0,76,0},{69,0,0,0,66,69},{71,0,0,67,0,64},{0,0,67,71,0,0},
             {72,0,76,79,0,76},{74,0,0,71,0,0},{67,0,69,72,0,71},{69,0,0,0,0,0}},
            {{0,0,0,62,67,71},{74,0,69,0,0,0},{0,0,64,67,71,74},{76,0,0,0,74,71},
             {69,0,72,76,0,0},{0,74,0,67,0,0},{69,0,67,64,0,0},{62,0,0,0,0,0}},
            {{79,0,78,74,0,71},{69,0,0,74,0,0},{76,0,74,71,0,67},{64,0,0,0,0,0},
             {0,0,69,72,0,76},{74,0,0,0,0,71},{67,0,0,64,67,69},{74,0,0,0,0,0}}
        };
        float expression=(.84f+.16f*sun)*(1.f-.12f*wind-.12f*water);
        auto q=chord[k];
        if(step==0){
            float root=pitch(q[0]);
            tone(root,.094f*expression,1.15f,-.06f,0,.046f);
            tone(root*2,.045f*expression,.69f,.17f,.015f,.027f);
            if(part!=1 && part!=4){
                for(int n:{1,3})tone(pitch(q[n]),.036f*expression,1.37f,n==1?-.68f:.58f,0,.49f);
            }
        }
        if(step==1 || step==3 || (step==5 && bar%4!=3)){
            int i=step==1?1:(step==3?3:2);
            int id=(part%2==0)?i:4-i;
            key(q[id],expression*(step==5?.026f:.042f),-.41f+.09f*i,.012f);
        }
        int note=phrase[part%3][k][step];
        if(note){
            float intensity=(step==0?.102f:.079f)*expression;
            key(note,intensity,.17f+.12f*noise(),.023f,part!=1);
            if(part>=3 && step==0)key(note+12,intensity*.28f,-.48f,.068f,true);
        }
    }
    void transitions(const State& s){
        if(playing && s.t>=last.t){
            if(s.light!=last.light){
                click=.26f;
                tone(650,.17f,.032f,-.49f,0,.0007f,120);
                tone(1950,.09f,.019f,-.52f,.046f,.0005f);
                tone(290,.09f,.048f,-.48f,.05f,.0008f,-40);
                if(s.light){
                    for(int i=0;i<4;++i)
                        tone(i%2?1720.f:2290.f,.027f,.079f,.52f-i*.18f,
                            .6f+.154f*i,.019f,i%2?400.f:-720.f);
                }
            }
            if(s.pourTime<last.pourTime){
                tone(414,.12f,.111f,-.32f,0,.014f,-230);
                tone(661,.099f,.087f,-.48f,.113f,.009f,-182);
                bubble=0;
            }
            if(s.antTime<last.antTime){
                foot=0;
                key(59,.078f,.37f);
                key(54,.078f,.32f,.14f);
            }
            if(s.windTime<last.windTime){
                tone(187,.063f,.5f,-.66f,0,.29f,-88);
                tone(230,.037f,.5f,.63f,.27f,.28f,-92);
            }
            if(s.discoveries>last.discoveries && !s.seen){
                key(79,.067f,-.15f,.12f,true);
                key(86,.043f,.36f,.31f,true);
            }
            // 施工会在洪水或蚁群干扰时暂停。只有收到新进度才让齿轮继续运转。
            if(s.build>last.build)gearHold=rate/7;
            if(s.build==1 && last.build<1){
                tone(225,.038f,.61f,.06f,0,.17f,-112);
                tone(453,.016f,.44f,-.16f,.035f,.12f,-196);
            }
            if(int(s.build*12)>int(last.build*12)){
                click=.105f;
                tone(674,.053f,.073f,-.13f,.005f,.001f,124);
                tone(2185,.055f,.019f,.08f,.039f,.001f);
            }
            if(s.seen && !last.seen){
                int i=0;
                for(int n:{43,55,62,71,74,81,83,86}){
                    key(n,.13f-.006f*i,-.55f+.15f*i,.09f*i,true);
                    tone(pitch(n),.048f,1.52f,.52f-.142f*i,.11f*i,.37f);
                    ++i;
                }
            }
        }
        if(!playing)sun=s.sun;
        playing=true;
        last=s;
    }
    // 强度贴近目标时停止递减，避免长时间停在次正规数区间。
    static void follow(float& value,float target,float speed){
        float diff=target-value;
        value=std::abs(diff)<.0001f?target:value+diff*speed;
    }
    void ambience(const State& s,float& l,float& r){
        follow(water,s.water,.00063f);
        follow(wind,s.wind,.00054f);
        follow(ant,s.ant,.00083f);
        follow(sun,s.sun,.00031f);
        bool scanning=s.build==1.f && !s.seen;
        follow(motor,gearHold>0?1.f:(scanning?.37f:0.f),.00069f);
        if(gearHold>0)--gearHold;
        float n=noise(), n2=noise();
        fast+=.26f*(n-fast);
        slow+=.031f*(n-slow);
        bass+=.008f*(n2-bass);
        air+=.11f*(n2-air);
        rumble+=.004f*(n-rumble);
        float gust=wind*(.63f+.19f*wave(.77f));
        float rush=gust*(bass*1.67f+rumble*.8f+.11f*slow);
        float flow=water*(.52f+.13f*wave(.69f)+.12f*wave(.81f));
        float stream=flow*(.11f*(fast-slow)+.43f*slow+.075f*air);
        float gears=motor*(.028f*wave(117)+.019f*wave(351)+.044f*fast)
                        *(.66f+.34f*wave(11.7f));
        float dry=click*(n-slow)+gears;
        click=click>.00001f?click*.992f:0.f;
        float pan=wave(.28f)*.42f;
        l+=rush*(1.f+pan)+stream+dry + .006f*slow;
        r+=rush*(1.f-pan)+stream*.8f+flow*.12f*air+dry*.68f+.006f*bass;
        if(water>.03f && --bubble<=0){
            bubble=int(2600+1710*noise());
            float p=.64f*noise();
            float f=780+496*noise();
            tone(f,(.039f+.021f*noise())*water,.034f,p,0,.0015f,-.42f*f);
        }
        if(ant>.03f && --foot<=0){
            foot=int(9420+1700*noise());
            float p=std::clamp(s.bug.x/8.f,-.9f,.9f);
            tone(69,.18f*ant,.071f,p,0,.003f,52);
            tone(185,.081f*ant,.042f,p,.008f,.001f,180);
            tone(1320,.042f*ant,.021f,p,.041f,.001f);
            click=.051f*ant;
        }
    }
    static short encode(float x){
        x*=1.88f;
        return short(31200*x/std::sqrt(1.f+x*x));
    }
    void mix(const State& s,short* output,int frames,bool quiet){
        if(!quiet)transitions(s);
        else last=s;
        for(int i=0;i<frames;i++){
            if(quiet && fade<=0){
                std::fill(output+i*2,output+frames*2,short(0));
                break;
            }
            fade=std::clamp(fade+(quiet?-.002f:.001f),0.f,1.f);
            music();
            float l=0,r=0;
            ambience(s,l,r);
            for(auto& v:voices){
                if(v.volume<.00008f)continue;
                if(v.delay>0){--v.delay;continue;}
                v.attack=std::min(1.f,v.attack+v.rise);
                float q=sine(v.phase)*v.volume*v.attack;
                v.phase+=v.step+v.bend;
                if(v.phase>=tableSize)v.phase-=tableSize;
                v.bend*=v.pitchDecay;
                v.volume*=v.decay;
                l+=q*v.left;r+=q*v.right;
            }
            float h=a.read(), j=b.read(), k=c.read(), m=d.read();
            a.write(l+.32f*(h+j+k+m));
            b.write(r+.32f*(h-j+k-m));
            c.write(l+.32f*(h+j-k-m));
            d.write(r+.32f*(h-j-k+m));
            output[2*i]=encode(fade*(l+.21f*(h+j-k)));
            output[2*i+1]=encode(fade*(r+.21f*(j+k-m)));
            ++clock;
        }
    }

    // 播放线程独占设备和合成器。主线程只交换场景快照，不依赖图形帧率。
    std::thread worker;
    std::atomic<bool> run{false};
    std::mutex guard;
    State current{};
    bool silent=true;
    void playback(){
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,rate,rate*4,4,16,0};
        HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!event)return;
        HWAVEOUT out=nullptr;
        if(waveOutOpen(&out,WAVE_MAPPER,&fmt,(DWORD_PTR)event,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){
            CloseHandle(event);
            return;
        }
        std::array<std::array<short,2*block>,3> data{};
        WAVEHDR hdr[3]{};
        int count=0;
        for(auto& h:hdr){
            h.lpData=reinterpret_cast<char*>(data[count].data());
            h.dwBufferLength=block*4;
            if(waveOutPrepareHeader(out,&h,sizeof h)!=MMSYSERR_NOERROR)break;
            ++count;
        }
        int index=0;
        while(count==3 && run.load()){
            auto& h=hdr[index];
            if(h.dwFlags&WHDR_INQUEUE){
                WaitForSingleObject(event,25);
                continue;
            }
            State s;
            bool quiet;
            {
                std::lock_guard<std::mutex> lock(guard);
                s=current;quiet=silent||s.paused;
            }
            mix(s,data[index].data(),block,quiet);
            if(waveOutWrite(out,&h,sizeof h)!=MMSYSERR_NOERROR)break;
            index=(index+1)%3;
        }
        // 关窗时等最后一块淡出再释放设备。设备卡住也不会无限等待。
        if(count==3 && fade>0){
            auto& tail=hdr[index];
            for(int i=0;i<5 && (tail.dwFlags&WHDR_INQUEUE);++i)WaitForSingleObject(event,20);
            if(!(tail.dwFlags&WHDR_INQUEUE)){
                mix(last,data[index].data(),block,true);
                waveOutWrite(out,&tail,sizeof tail);
                for(int i=0;i<6 && (tail.dwFlags&WHDR_INQUEUE);++i)WaitForSingleObject(event,20);
            }
        }
        waveOutReset(out);
        for(int i=0;i<count;i++)waveOutUnprepareHeader(out,&hdr[i],sizeof(WAVEHDR));
        waveOutClose(out);
        CloseHandle(event);
    }
public:
    Sound(){for(int i=0;i<=tableSize;i++)table[i]=std::sin(TAU*i/tableSize);}
    void start(){
        if(worker.joinable())return;
        run.store(true);
        worker=std::thread([this]{playback();});
    }
    void update(const State& s,bool muted){
        std::lock_guard<std::mutex> lock(guard);
        current=s;silent=muted;
    }
    // 离线专用。传入的缓冲区须有 2*frames 个采样位置。
    void synth(const State& s,short* stereo,int frames){
        if(!worker.joinable() && frames>0)mix(s,stereo,frames,s.paused);
    }
    ~Sound(){
        run.store(false);
        if(worker.joinable())worker.join();
    }
};
