#pragma once
#include "GameTypes.hpp"
#include "RoguePixels.hpp"
namespace hollow {
enum class HeroMove { Idle, Walk, Slash, Cast, Roll, Hurt, Reach, Fall };
struct HeroFrames {
    HeroMove move = HeroMove::Idle;
    Vector2 face{0,1};
    float elapsed = 0;
    struct Clip { int frames; float seconds; };
    static constexpr Clip clip(HeroMove m) {
        constexpr Clip clips[]={{4,.24f},{8,.095f},{6,.032f},{5,.045f},{6,.028f},{3,.05f},{4,.07f},{6,.09f}};
        return clips[int(m)];
    }
    void play(HeroMove m, Vector2 direction) {
        move=m; elapsed=0;
        if(Vector2LengthSqr(direction)>.001f) face=Vector2Normalize(direction);
    }
    void tick(float dt, Vector2 travel) {
        // Advance the gait by distance so faster builds keep their feet in time.
        elapsed+=move==HeroMove::Walk?Vector2Length(travel)/72.f:dt;
        Clip c=clip(move);
        if(move==HeroMove::Fall) return;
        if(move!=HeroMove::Idle && move!=HeroMove::Walk && elapsed<c.frames*c.seconds) return;
        bool walking=Vector2LengthSqr(travel)>.0001f;
        HeroMove next=walking?HeroMove::Walk:HeroMove::Idle;
        if(next!=move) play(next,travel);
        else if(walking) face=Vector2Normalize(travel);
        elapsed=std::fmod(elapsed,clip(next).frames*clip(next).seconds);
    }
    void draw(Vector2 feet) const {
        int f=std::min(clip(move).frames-1,int(elapsed/clip(move).seconds));
        float phase=float(f)/clip(move).frames,beat=std::sin(phase*PI);
        float gait=move==HeroMove::Walk?std::sin(phase*2*PI):0.f;
        float sign=face.x<0?-1.f:1.f;
        bool side=std::abs(face.x)>.5f,rear=face.y<-.45f;
        int bx=int(std::round(feet.x)),by=int(std::round(feet.y));
        DrawEllipse(bx,by,6,2,{17,17,23,110});
        Vector2 hand={feet.x+sign*(6+beat*6),feet.y-16};
        for(int row=0;row<rogue::height;row++)for(int col=0;col<rogue::width;col++){
            char pixel=rogue::pattern[row][col];
            if(row<12 && (rear||side))pixel=rear?rogue::back[row][col]:rogue::profile[row][col];
            Color c=rogue::pigment(pixel);if(!c.a)continue;
            float x=col-(rogue::width-1)*.5f,y=float(row)-41;
            bool arm=row>=14 && row<=27 && std::abs(x)>=5.5f;
            if(rear && row>=12 && row<=19 && std::abs(x)<2.5f)c={51,48,50,255};
            if(rear && row>=20 && row<=30 && std::abs(x)<3 && (pixel=='P'||pixel=='p'))c=rogue::pigment(row<23?'b':'g');
            if(row>28){float leg=(row-28)/13.f*(x<0?-1:1);x+=gait*leg*(side?4:1);y-=std::max(0.f,gait*leg)*3;}
            else y+=std::abs(gait)*.9f;
            if(move==HeroMove::Idle){
                if(row<22 && (f==1||f==2))y-=1;
                if(arm && f==2)x+=col<8?-1:1;
                if(row>=20 && row<28 && f==3 && x>1 && x<4)x+=1;
            }
            if(move==HeroMove::Slash){x+=(41-row)*.13f*(f==0?-.55f:beat);y+=beat*2*(41-row)/41;}
            if(move==HeroMove::Reach && arm && col>=8)x+=(row-14)*beat*.42f;
            if(side)x=x*.84f+(row<12?.75f:0.f);
            if(move==HeroMove::Hurt)x-=2*beat*(41-row)/41;
            if(move==HeroMove::Reach){y+=4*beat*(41-row)/41;x+=2*beat;}
            if(arm){
                float bend=(row-14)/13.f;
                if(move==HeroMove::Walk)x-=gait*bend*(col<8?-2:2);
                if(move==HeroMove::Cast){x+=(col<8?-1:1)*bend*4*beat;y-=bend*10*beat;}
                if(move==HeroMove::Slash && col>=8){x+=bend*8*beat;y-=bend*(f<2?6:2);}
            }
            if(move==HeroMove::Roll || move==HeroMove::Fall){
                float angle=move==HeroMove::Roll?phase*2*PI:f*PI/10;
                float v=(y+17)*(move==HeroMove::Roll?.55f:1.f);
                float u=x*std::cos(angle)-v*std::sin(angle);
                y=x*std::sin(angle)+v*std::cos(angle)-(move==HeroMove::Roll?9.f:17.f-f*2.5f);x=u;
            }
            int dx=bx+int(std::floor(sign*x+.5f)),dy=by+int(std::round(y));
            DrawPixel(dx,dy,c);
            if(row==25 && col>=rogue::width-5)hand={float(dx),float(dy)};
        }
        if(move==HeroMove::Slash){
            float angle=(-125+f*43)*DEG2RAD;
            DrawLineEx(hand,{hand.x+sign*std::cos(angle)*10,hand.y+std::sin(angle)*10},1.5f,bone);
        }
    }
};
}
