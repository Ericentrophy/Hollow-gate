#pragma once
#include "GameTypes.hpp"
#include <cstdint>
#include <random>
namespace hollow {
enum class Cue {Slash,Dash,Cast,Blast,Hit,Crit,Shatter,Normal,Magic,Rare,Unique,Click,Craft};
struct SoundSynth {
    std::array<std::array<Sound,2>,13> voices{};std::array<int,13> next{};bool enabled=false,muted=false;
    void init(){
        InitAudioDevice();enabled=IsAudioDeviceReady();if(!enabled)return;
        std::mt19937 noise(873);std::uniform_real_distribution<float> white(-1,1);
        for(int k=0;k<13;++k){
            bool chime=k>=7;int notes=k==12?4:k<11&&chime?k-6:1;
            float length=k==11?.045f:chime?.19f+.065f*notes:k==3?.35f:.16f;
            std::vector<int16_t> pcm(size_t(44100*length));double phase=0;float grit=0;
            for(size_t i=0;i<pcm.size();++i){float t=float(i)/44100,u=t/length;double sample=0;
                if(chime){for(int j=0;j<notes;++j){float age=t-j*.065f;if(age<0)continue;
                    double freq=(k==12?370:480+28*k)*std::array{1.,1.25,1.5,2.}[j];
                    sample+=std::sin(2*PI*freq*age)*std::exp(-20*age)*std::min(1.f,age/.003f);}}
                else{double f=std::array{1300,310,160,190,220,560,3200}[k]*std::pow(k==1||k==2?4.:.18,u);
                    phase+=2*PI*f/44100;grit+=.35f*(white(noise)-grit);
                    sample=(.65*std::sin(phase)+grit*(k==6?1.8:1))*std::exp(-3*u);}
                pcm[i]=int16_t(std::clamp(sample*.45*std::min(1.f,t/.002f)*std::min(1.f,(length-t)/.008f),-1.,1.)*32767);}
            Wave wave{};wave.frameCount=unsigned(pcm.size());wave.sampleRate=44100;wave.sampleSize=16;wave.channels=1;wave.data=pcm.data();
            for(auto& s:voices[k]){s=LoadSoundFromWave(wave);if(s.frameCount)SetSoundVolume(s,.48f);}
        }
    }
    void play(Cue c){if(!enabled||muted)return;int k=int(c);Sound s=voices[k][next[k]++%2];if(s.frameCount){StopSound(s);SetSoundPitch(s,GetRandomValue(92,108)/100.f);PlaySound(s);}}
    void toggle(){muted=!muted;if(muted&&enabled)for(auto& pair:voices)for(auto s:pair)if(s.frameCount)StopSound(s);}
    ~SoundSynth(){if(enabled){for(auto& pair:voices)for(auto s:pair)if(s.frameCount)UnloadSound(s);CloseAudioDevice();}}
};
struct Impact {
    struct Pixel {Vector2 p{},v{};Color c{};float life=0;};
    struct Mark {Vector2 p{};Color c{};int size=0;};
    std::array<Pixel,384> pixels{};std::array<Mark,96> marks{};
    size_t next=0,mark=0;float trauma=0,freeze=0,clock=0;SoundSynth sound;
    void burst(Vector2 p,Color c,int n){
        for(int i=0;i<n;++i){float a=GetRandomValue(0,628)/100.f,s=GetRandomValue(20,95);
            pixels[next]={p,{s*std::cos(a),s*std::sin(a)},c,.16f+.012f*(i%14)};next=(next+1)%pixels.size();}
    }
    void hit(Vector2 p,Cue cue,Color c,bool heavy){sound.play(cue);trauma=std::min(1.f,trauma+(heavy?.6f:.3f));freeze=std::max(freeze,heavy?.055f:.023f);
        burst(p,c,heavy?28:12);marks[mark]={p,Fade(c,.24f),heavy?7:4};mark=(mark+1)%marks.size();}
    float update(float dt){clock+=dt;trauma=std::max(0.f,trauma-1.8f*dt);float stop=std::min(dt,freeze);freeze-=stop;dt-=stop;
        for(auto& x:pixels)if(x.life>0){x.life-=dt;x.p=Vector2Add(x.p,Vector2Scale(x.v,dt));x.v.y+=55*dt;}return dt;}
    Camera2D camera()const{float k=trauma*trauma;return {{240+std::round(5*k*std::sin(clock*87)),135+std::round(4*k*std::sin(clock*119))},{240,135},2*k*std::sin(clock*73),1};}
    void floor()const{for(auto& m:marks)if(m.size)DrawEllipse(int(m.p.x),int(m.p.y),float(m.size),m.size*.48f,m.c);}
    void air()const{for(auto& x:pixels)if(x.life>0)DrawRectangle(int(x.p.x),int(x.p.y),2,2,Fade(x.c,std::min(1.f,4*x.life)));}
    void clear(){pixels={};marks={};freeze=trauma=0;}
};
}

