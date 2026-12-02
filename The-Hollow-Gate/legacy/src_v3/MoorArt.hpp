#pragma once
#include "GameTypes.hpp"
#include <cstdint>
namespace hollow::moor {
constexpr Color night{20,27,36,255}, ridge{51,64,78,255}, heath{47,57,53,255},
    moss{64,74,61,255}, earth{74,68,61,255}, rock{90,92,86,255}, wood{58,46,44,255},
    beam{108,79,55,255}, tile{66,66,80,255}, trim{131,121,109,255},
    amber{245,177,86,255}, honey{255,222,146,255}, water{37,62,71,255};
inline unsigned noise(int x,int y){
    uint32_t n=uint32_t(x)*0x8da6b343u ^ uint32_t(y)*0xd8163841u;
    n^=n>>16;n*=0x7feb352du;return n^(n>>15);
}
inline void tri(int ax,int ay,int bx,int by,int cx,int cy,Color color){
    // Raylib expects counterclockwise vertices in screen coordinates.
    Vector2 a{float(ax),float(ay)},b{float(bx),float(by)},c{float(cx),float(cy)};
    if((bx-ax)*(cy-ay)>(by-ay)*(cx-ax))std::swap(b,c);
    DrawTriangle(a,b,c,color);
}
inline void pine(int x,int y,int h,Color shade,Color light){
    DrawRectangle(x-1,y-h/2,3,h/2,wood);
    for(int k=0;k<3;k++){
        int tip=y-h+k*h/6,w=(k+2)*h/15,base=tip+h/2;
        tri(x,tip,x-w,base,x+w,base-3,shade);
        tri(x,tip,x-w,base,x+1,base-5,light);
    }
}
inline void lantern(int x,int y,float t){
    DrawEllipse(x,y,12,9,{236,155,69,18});DrawRectangle(x-3,y-5,6,9,night);
    DrawRectangle(x-2,y-3,4,5,amber);DrawRectangle(x-1,y-2,1,3+int(std::sin(t*6)>0),honey);
    DrawRectangle(x-3,y-5,6,1,trim);
}
inline int river(int y){return 628+int(13*std::sin(y*.031)+8*std::sin(y*.013));}
inline bool crossing(float y){return std::abs(y-140)<13||std::abs(y-292)<12;}
inline int trail(int x){return 178+int(38*std::sin(x*.009));}
inline void landscape(int left,int top,float t){
    ClearBackground(heath);
    for(int y=4*(top/4-2);y<top+H+8;y+=4){
        int bank=river(y);
        DrawRectangle(bank-20,y,42,4,earth);DrawRectangle(bank-16,y,34,4,water);
        int ripple=int(noise(y,4)%22);
        DrawRectangle(bank-14+ripple,y,3+int(noise(y,8)%5),1,{73,99,103,255});
    }
    for(int x=4*(left/4-2);x<left+W+8;x+=4){
        int y=trail(x);if(std::abs(x-river(y))>19)DrawRectangle(x,y-11,4,24,earth);
    }
    for(int y=(top/8-1)*8;y<top+H+8;y+=8)for(int x=(left/10-1)*10;x<left+W+10;x+=10){
        unsigned n=noise(x,y);int px=x+n%8,py=y+(n>>5)%7;
        if(std::abs(px-river(py))<20)continue;
        if(std::abs(py-trail(px))<13){DrawRectangle(px,py,2+n%5,1,{110,96,80,255});continue;}
        if(n%5==0){DrawLine(px,py,px-2,py-3,moss);DrawLine(px,py,px+1,py-2,moss);}
        else if(n%7==0)DrawRectangle(px,py,3,1,{89,89,73,255});
    }
    for(int y:{140,292}){
        int x=river(y);DrawRectangle(x-28,y-13,58,27,night);
        for(int i=-27;i<29;i+=4)DrawRectangle(x+i,y-11,3,23,((i+27)%12)?beam:earth);
        for(int edge:{-13,12}){DrawRectangle(x-30,y+edge,62,2,trim);
            for(int k:{-28,0,28})DrawRectangle(x+k,y+edge-3,3,5,wood);}
    }
    for(int i=0;i<16;i++){
        int x=left+int(std::fmod(i*157.f+t*35,488.f)),y=top+int(std::fmod(i*43.f+t*91,278.f));
        DrawLine(x,y,x-2,y+4,{163,183,182,47});
    }
}
inline void house(Rectangle r,int id,bool restored,float t){
    int x=int(r.x),y=int(r.y),w=int(r.width),h=int(r.height),base=y+h;
    DrawEllipse(x+w/2+5,base,w/2+5,5,{14,22,29,95});
    if(!restored){
        for(int i=0;i<w;i+=7){
            int high=3+int(noise(i,id)%7)+(i<8?11:0);
            DrawRectangle(x+i,base-high,6,high,slate);DrawRectangle(x+i,base-high,6,2,rock);
        }
        DrawLineEx({float(x+4),float(base-20)},{float(x+w-9),float(base-2)},3,wood);
        DrawLine(x+4,base-21,x+w-8,base-3,beam);
        for(int i=0;i<5;i++)DrawRectangle(x+int(noise(i,id+20)%w),base+int(noise(i,id)%4),4,2,rock);
        return;
    }
    if(h>=25){y-=21;h+=21;} Color roof=id==1?Color{100,66,60,255}:id==4?Color{62,82,74,255}:tile;
    DrawRectangle(x,y,w,h,wood);DrawRectangle(x+3,y+2,w-6,h-4,{109,100,84,255});
    for(int i=0;i<w;i+=w/3)DrawRectangle(x+i,y,3,h,wood);
    DrawLineEx({float(x+3),float(base-3)},{float(x+w/3-1),float(y+7)},2,beam);
    DrawRectangle(x-2,base-3,w+4,3,rock);
    DrawRectangle(x+w-17,y-22,7,16,slate);DrawRectangle(x+w-18,y-23,9,2,rock);
    for(int row=0;row<19;row++){
        int inset=(18-row)/2;
        DrawRectangle(x-5+inset,y-14+row,w+10-inset*2,1,row%5==4?ColorBrightness(roof,-.2f):roof);
        if(row%5==2)for(int k=8+row%3;k<w-2;k+=11)DrawRectangle(x+k,y-14+row,4,1,ColorBrightness(roof,.12f));
    }
    DrawRectangle(x-5,y+5,w+10,3,wood);
    int doorH=h>=25?44:12;
    DrawRectangle(x+w/2-7,base-doorH-1,14,doorH+1,wood);
    DrawRectangle(x+w/2-6,base-doorH,12,doorH,night);
    DrawRectangle(x+w/2-5,base-doorH+2,9,doorH-3,beam);
    DrawPixel(x+w/2+1,base-7,honey);
    for(int xx:{x+6,x+w-15}){
        DrawRectangle(xx,base-16,8,10,wood);DrawRectangle(xx+1,base-15,6,7,amber);
        DrawLine(xx+4,base-15,xx+4,base-9,wood);DrawRectangle(xx-1,base-8,10,2,beam);
    }
    lantern(x+w/2+9,base-11,t+id);
    if(id==0)crest(x+w/2-5,y-10);
    if(id==1){DrawRectangle(x+w-2,y+5,14,2,beam);DrawRectangle(x+w+2,y+9,10,7,wood);
        DrawRectangle(x+w+4,y+12,6,2,bone);}
}
inline void yard(int x,int y,int id,float t){
    // Small groups of props tell each building's story at walking scale.
    if(id==1||id==3){
        for(int k=0;k<3;k++){int xx=x-10+k*5,yy=y+2+(k%2)*3;
            DrawRectangle(xx-2,yy-6,5,6,beam);DrawEllipse(xx,yy-6,3,2,earth);
            DrawRectangle(xx-2,yy-4,5,1,trim);DrawRectangle(xx-2,yy-1,5,1,wood);}
        DrawRectangle(x+17,y-3,12,2,beam);DrawRectangle(x+18,y-1,2,3,wood);DrawRectangle(x+26,y-1,2,3,wood);
    }else if(id==2||id==8){
        DrawCircleLines(x+1,y-3,5,beam);DrawLine(x-4,y-3,x+6,y-3,beam);
        DrawLine(x+1,y-8,x+1,y+2,beam);DrawRectangle(x-6,y-8,17,3,wood);
    }else if(id==4||id==7){
        for(int k=0;k<7;k++){int xx=x+k*3,yy=y+k%2;
            DrawLine(xx,yy,xx+1,yy-5,moss);DrawPixel(xx+1,yy-6,k%2?gold:violet);}
    }else{
        DrawRectangle(x-7,y-4,15,2,beam);DrawRectangle(x-6,y-6,2,8,wood);DrawRectangle(x+5,y-6,2,8,wood);
    }
    if(id==0||id==1){DrawRectangle(x+33,y-16,2,17,wood);DrawRectangle(x+29,y-16,6,2,beam);
        lantern(x+29,y-10,t);}
}
inline void engine(Vector2 center,float t,bool sealed){
    int x=int(center.x),y=int(center.y);
    DrawEllipse(x,y+3,22,7,night);DrawEllipseLines(x,y+2,20,6,trim);
    for(int side:{-1,1}){
        int foot=x+side*13;
        tri(foot-5,y,foot+4,y,foot+side*5,y-28,slate);
        tri(foot,y-2,foot+side*5,y-28,foot+side*8,y-15,rock);
        DrawLine(foot,y-4,foot+side*4,y-20,violet);
    }
    int cy=y-16+int(2*std::sin(t*2));
    tri(x-7,cy,x,cy-11,x+5,cy,violet);tri(x-7,cy,x+5,cy,x,cy+9,{101,76,143,255});
    if(!sealed)DrawLine(x,cy-8,x+2,cy-1,bone);
    crest(x-5,y-4);
}
inline void sky(float t,bool dawn){
    ClearBackground(night);
    Color bands[]={night,{41,46,65,255},{62,60,77,255},{94,77,82,255},{136,99,87,255}};
    for(int i=0;i<5;i++)DrawRectangle(0,i*25,W,26,bands[i]);
    DrawCircle(dawn?80:369,50,12,dawn?honey:bone);
    for(int k=0;k<3;k++)for(int x=0;x<W;x+=2){
        int y=72+23*k+int(std::sin(x*.022+k)*10+std::sin(x*.053+k)*4);
        DrawRectangle(x,y,2,166-y,k==0?ridge:k==1?Color{43,52,60,255}:heath);
    }
    for(int i=0;i<5;i++){int x=68+i*9,y=54+int(noise(i,4)%19);
        DrawRectangle(x,y,8,90-y,ridge);DrawRectangle(x,y-2,2,3,ridge);DrawRectangle(x+6,y-2,2,3,ridge);}
    for(int i=0;i<36;i++){int x=int(noise(i,2)%480);pine(x,134+int(noise(i,6)%9),13+i%16,night,{34,47,49,255});}
    for(int i=0;i<3;i++)house({float(336+i*32),126.f+i%2*3,28,15},i,true,t);
    DrawRectangle(0,146,W,22,earth);
    for(int i=0;i<130;i++)DrawRectangle(noise(i,3)%480,148+noise(i,7)%18,2+i%6,1,heath);
}
inline void monster(Vector2 p,int floor,bool boss,Color coat,float t){
    int x=int(p.x),y=int(p.y),w=boss?13:6,h=boss?45:23;
    DrawEllipse(x,y,w+1,3,{11,14,20,120});
    if(boss){
        for(int side:{-1,1}){
            tri(x+side*3,y-30,x+side*20,y-40,x+side*13,y-15,ColorBrightness(coat,-.35f));
            DrawLine(x+side*20,y-40,x+side*8,y-30,trim);
            tri(x+side*3,y-40,x+side*9,y-47,x+side*12,y-51,rock);
            DrawRectangle(x+side*5-2,y-5,5,5,night);
        }
    }
    int sway=int(std::sin(t*5+x)*1.4f);
    tri(x+sway,y-h,x-w-2,y-1,x+w+2,y-3,ColorBrightness(coat,-.45f));
    tri(x+sway,y-h,x-w+1,y-2,x+2,y-5,coat);
    DrawRectangle(x-3+sway,y-h,7,6,night);DrawRectangle(x-2+sway,y-h+2,4,1,floor==3?violet:amber);
    if(floor>=2){tri(x-4,y-h+2,x-7,y-h-5,x-1,y-h,trim);tri(x+4,y-h+1,x+7,y-h-5,x+2,y-h,trim);}
    DrawLine(x+w,y-3,x+w+3,y-h-1,rock);DrawPixel(x+w+3,y-h-2,bone);
}
}

