#pragma once
#include <raylib.h>
#include <raymath.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace hollow {
constexpr int W=480,H=270;
constexpr Color ink{24,23,31,255}, bone{231,221,195,255}, gold{222,171,95,255},
    jade{106,171,150,255}, violet{171,120,222,255}, rust{186,97,77,255}, slate{78,76,87,255};
enum class GameState {IntroCutscene,VillageHub,DungeonFloor,EndingReveal};
enum class QuestType {Repairs,Supplies,Herbs,Household,Commission};
enum class QuestStatus {Available,Accepted,Completed};
enum class BuildingId {Hall,Inn,Smith,Merchant,Alchemist,Guild,Mill,Cook,Mason,Scribe,Residence};
enum class NpcId {Mayor,Innkeeper,Smith,Merchant,Alchemist,Captain,Miller,Cook,Mason,Scribe};
struct NpcRecord {int affinity=0; QuestStatus status=QuestStatus::Available;};
struct BuildingState {bool restored=true; int coins=0,mats=0,paid=0,delivered=0;};
struct PlayerStats {
    int hp=18,maxHp=30,atk=5,def=1; float spd=72;
    int level=1,exp=0,potions=1,coins=8,materials=2,herbs=0,seals=0;
    void gain(int xp){exp+=xp;while(exp>=level*10){exp-=level*10;++level;maxHp+=2;hp+=2;}}
};
struct Input {
    Vector2 move{},mouse{-1,-1}; bool mouseAttack{},click{},use{},back{},recall{},attack{},drink{},dash{},train{},advance{};
    int choice=-1,cycle=0;
};
inline bool near(Vector2 a,Vector2 b,float r){return Vector2Distance(a,b)<=r;}
inline void crest(int x,int y,int s=1){
    DrawRectangle(x,y,11*s,8*s,gold);DrawRectangle(x+s,y+8*s,9*s,2*s,gold);
    DrawRectangle(x+3*s,y+10*s,5*s,2*s,gold);DrawRectangle(x+s,y+s,9*s,6*s,ink);
    for(int i=0;i<3;++i) DrawRectangle(x+(2+i*3)*s,y+(i==1?2:3)*s,s,3*s,gold);
    DrawRectangle(x+2*s,y+5*s,7*s,s,gold);
}
inline void person(Vector2 p,Color coat,float walk=0){
    int x=int(p.x),y=int(p.y),step=int(2*std::sin(walk));
    const Color hair{61,44,41,255},skin{193,143,111,255},leather{91,64,49,255};
    DrawEllipse(x,y,7,2,Fade(BLACK,.4f));
    DrawRectangle(x-5,y-13,4,12+step,ink);DrawRectangle(x+1,y-13,4,12-step,ink);
    DrawRectangle(x-6,y-3+step,5,3,leather);DrawRectangle(x+1,y-3-step,5,3,leather);
    DrawRectangle(x-5,y-25,10,15,ColorBrightness(coat,-.32f));
    DrawRectangle(x-4,y-25,7,10,coat);DrawRectangle(x-5,y-16,10,2,leather);
    DrawRectangle(x-7,y-24,3,11,coat);DrawRectangle(x+4,y-24,3,11,ColorBrightness(coat,-.2f));
    DrawRectangle(x-7,y-14,3,3,skin);DrawRectangle(x+4,y-14,3,3,skin);
    DrawRectangle(x-4,y-34,8,9,hair);DrawRectangle(x-3,y-31,6,6,skin);
    DrawPixel(x-2,y-30,ink);DrawPixel(x+2,y-30,ink);
    DrawRectangle(x-3,y-26,6,2,ColorBrightness(coat,.2f));
}
inline void gate(Vector2 p,Color c,float time){
    DrawCircleGradient({p.x,p.y-4},22+2*std::sin(time*3),Fade(c,.45f),Fade(c,0));
    DrawEllipse(int(p.x),int(p.y)-16,12,22,c);DrawEllipse(int(p.x),int(p.y)-16,8,18,ink);
}
inline void hud(const PlayerStats& p,const char* title){
    DrawRectangle(0,0,W,30,{20,24,30,244});DrawRectangle(0,30,W,1,{101,85,68,255});
    DrawText(title,8,3,10,bone);
    DrawRectangle(8,17,78,6,{72,47,51,255});
    DrawRectangle(9,18,76*std::clamp(p.hp,0,p.maxHp)/std::max(1,p.maxHp),4,{196,95,83,255});
    DrawText(TextFormat("%d/%d",p.hp,p.maxHp),91,15,10,bone);
    DrawText(TextFormat("Lv %d   ATK %d   DEF %d   Flasks %d",p.level,p.atk,p.def,p.potions),165,3,10,bone);
    DrawText(TextFormat("%d coin   %d mat   %d herbs   %d seals",p.coins,p.materials,p.herbs,p.seals),165,16,10,jade);
    DrawText("F1/F2",429,4,10,gold);
}
inline void footer(const char* action,const std::string& note){
    DrawRectangle(0,234,W,36,{20,24,30,242});DrawRectangle(0,234,W,1,{100,81,64,255});DrawText(action,7,237,10,bone);DrawText(note.c_str(),7,254,10,jade);
}
struct Option {std::string text;bool enabled=true;};
inline Rectangle optionRect(int i){return {37,94.f+22*i,406,20};}
inline void menu(const std::string& title,const std::string& detail,const std::array<Option,5>& choices,Vector2 mouse){
    DrawRectangle(0,35,W,199,Fade(BLACK,.56f));DrawRectangle(26,39,428,186,ink);DrawRectangleLines(26,39,428,186,gold);
    DrawText(title.c_str(),37,46,16,gold);DrawText(detail.c_str(),37,71,10,bone);
    for(int i=0;i<5;++i){if(choices[i].text.empty())continue;auto r=optionRect(i);
        DrawRectangleRec(r,CheckCollisionPointRec(mouse,r)?slate:Color{48,45,55,255});
        DrawText(TextFormat("%d  %s",i+1,choices[i].text.c_str()),int(r.x)+4,int(r.y)+5,10,choices[i].enabled?bone:GRAY);}
    DrawText("1-5 / click: choose       E / Esc: leave",37,209,10,jade);
}
inline int selection(const Input& in){
    if(in.click)for(int i=0;i<5;++i)if(CheckCollisionPointRec(in.mouse,optionRect(i)))return i;
    return in.choice;
}
}


