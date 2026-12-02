#pragma once
#include "BuildSystem.hpp"
#include "Impact.hpp"
#include <queue>
#include "HeroFrames.hpp"
#include "MoorArt.hpp"
namespace hollow {
enum class Action {Chase,Windup,Recovery};
struct Enemy {int id,hp,maxHp,atk,def;Vector2 p,aim{1,0};float speed,timer=0;Action action=Action::Chase;bool boss=false;float burn=0,burnClock=0,chill=0,ice=0,shock=0;int flash=0;};
struct Loot {Vector2 p;int coins,mats,herbs,seals;Gear gear{};int orb=0;bool supplies=true;};
enum class Outcome {Running,Home,Fallen,Next,Ending};
struct CombatAndDungeon {
    using Map=std::array<const char*,9>;
    inline static constexpr std::array<Map,3> maps{{
        {{"#######################","#.........#...........#","#..o......#.....o.....#","#.........#...........#","#.....................#","#.........#...........#","#..o......#.....o.....#","#.........#...........#","#######################"}},
        {{"#######################","#......#..............#","#..o...#....#####.....#","#......#....#.........#","#...........#.........#","#....####...#....o....#","#.......#...#.........#","#.......#.............#","#######################"}},
        {{"#######################","#.....................#","#...o.............o...#","#.....................#","#.....................#","#.....................#","#...o.............o...#","#.....................#","#######################"}}
    }};
    inline static constexpr std::array<const char*,3> names{"Forgotten Ruins","The Hollow Depths","The Sealed Chamber"};
    int floor=1; Vector2 pos{},facing{1,0},aim{1,0},dashDir{};
    float swing=0,cooldown=0,dash=0,dashWait=0,hit=0,time=0; HeroFrames hero;
    std::vector<int> hitIds;std::vector<Enemy> foes;std::vector<Loot> drops;std::string note;
    struct Bolt {Vector2 p,dir;float life;Cast cast;};
    std::vector<Bolt> bolts;
    int ward=0,mapMod=0; float wardClock=0;
    float rollBuffer=0,openingNotice=0;
    bool rewardForEvade=false;
    Cast cast{};float nova=0;bool crestRead=false;
    static Vector2 cell(int x,int y){return {float(20+20*x),float(58+20*y)};}
    static int xAt(float x){return int(std::floor((x-10)/20));}
    static int yAt(float y){return int(std::floor((y-48)/20));}
    bool wall(int x,int y)const{return x<0||x>=23||y<0||y>=9||maps[floor-1][y][x]!='.';}
    bool fits(Vector2 p,float r)const{
        for(int y=yAt(p.y-r);y<=yAt(p.y+r);++y)for(int x=xAt(p.x-r);x<=xAt(p.x+r);++x)
            if(wall(x,y)&&CheckCollisionCircleRec(p,r,{float(10+x*20),float(48+y*20),20,20}))return false;
        return true;
    }
    Vector2 slide(Vector2 p,Vector2 d,float r)const{if(fits({p.x+d.x,p.y},r))p.x+=d.x;if(fits({p.x,p.y+d.y},r))p.y+=d.y;return p;}
    bool line(Vector2 a,Vector2 b,float r)const{
        int n=std::max(1,int(std::ceil(Vector2Distance(a,b)/4)));
        for(int i=1;i<=n;++i)if(!fits(Vector2Lerp(a,b,float(i)/n),r))return false;return true;
    }
    static Vector2 toward(Vector2 a,Vector2 b,Vector2 fallback){return near(a,b,.01f)?fallback:Vector2Normalize(Vector2Subtract(b,a));}
    static bool arcHit(Vector2 a,Vector2 dir,Vector2 b,float range,float half){
        Vector2 d=Vector2Subtract(b,a);float len=Vector2Length(d);return len<=range&&Vector2DotProduct(dir,d)>=len*std::cos(half*DEG2RAD);
    }
    static void arc(Vector2 a,Vector2 dir,float r,float half,Color color){
        float angle=std::atan2(dir.y,dir.x)*RAD2DEG;
        DrawCircleSector(a,r,angle-half,angle+half,20,Fade(color,.3f));DrawCircleSectorLines(a,r,angle-half,angle+half,20,color);
    }
    void spawn(int x,int y,int hp,int atk,int def,float speed,bool boss=false){
        Enemy e{int(foes.size()+1),hp,hp,atk,def,cell(x,y),{1,0},speed};e.boss=boss;foes.push_back(e);
    }
    void enter(int f){*this=CombatAndDungeon{};floor=f;pos=cell(2,4);
        if(f==1){spawn(6,4,10,3,0,26);spawn(14,3,12,4,1,24);spawn(18,6,12,4,1,24);note="Warm braziers mark the old watch road.";}
        if(f==2){spawn(5,2,16,5,1,30);spawn(10,4,18,6,2,29);spawn(16,4,20,6,2,30);spawn(19,6,20,6,2,27);note="A royal survey mark survives beneath the dust.";}
        if(f==3){spawn(16,4,58,9,2,23,true);note="The crystals feed a crowned machine.";}
    }
    void collect(PlayerStats& p,Build& build,Impact& fx,bool all){
        std::erase_if(drops,[&](Loot& d){
            if(!all&&!near(pos,d.p,12))return false;
            if(d.supplies){p.coins+=d.coins;p.materials+=d.mats;p.herbs+=d.herbs;p.seals+=d.seals;
                ++build.orbs[d.orb];d.supplies=false;
                fx.sound.play(Cue(int(Cue::Normal)+d.gear.rarity));note=std::string("Recovered a ")+orbNames[d.orb]+" orb.";}
            if(build.take(d.gear))return true;
            note="Pack full. Gear remains here until you leave.";return false;
        });
    }
    void reap(PlayerStats& p,Build& build){
        std::erase_if(foes,[&](const Enemy& e){
            if(e.hp>0)return false;
            int roll=build.roll(1,100);int rarity=e.boss?3:roll<=44?0:roll<=76?1:roll<=95?2:3;
            drops.push_back({e.p,e.boss?30:floor*4,(e.boss?12:floor*2)*(mapMod?2:1),e.boss?3:1,floor>=2?1:0,build.generate(rarity),build.roll(0,5)});
            p.gain(e.boss?30:floor*5);return true;
        });
    }
    void damage(Enemy& e,const Cast& c,Build& build,Impact& fx,Vector2 source){
        if(e.hp<=0)return;
        bool crit=build.roll(1,100)<=(build.grade(0)==4?18:10);
        int amount=std::max(1,c.damage-e.def);if(crit)amount+=std::max(1,amount/2);
        if(e.shock>0)amount+=(amount+3)/4;e.hp-=amount;
        bool shatter=e.ice>0&&e.hp<=0;
        if(c.fire)e.burn=3;
        if(c.cold){if(e.chill>0)e.ice=.75f;e.chill=2.5f;}
        if(crit)e.shock=2;
        e.flash=crit||shatter?2:1;
        fx.hit(e.p,shatter?Cue::Shatter:crit?Cue::Crit:Cue::Hit,shatter?SKYBLUE:crit?gold:bone,crit||shatter);
        e.p=slide(e.p,Vector2Scale(toward(source,e.p,aim),crit?5.f:2.f),e.boss?6:4);
    }
    void strike(Build& build,Impact& fx){
        for(auto& e:foes){
            if(!arcHit(pos,aim,e.p,cast.radius,65)||!line(pos,e.p,1)||std::find(hitIds.begin(),hitIds.end(),e.id)!=hitIds.end())continue;
            hitIds.push_back(e.id);
            Cast blow=cast;
            if(e.action==Action::Recovery){blow.damage+=std::max(1,blow.damage/2);openingNotice=.7f;}
            damage(e,blow,build,fx,pos);
        }
    }
    void castSkill(PlayerStats& p,Build& build,Impact& fx){
        cast=build.resolve(p.atk);hero.play(cast.skill==0?HeroMove::Slash:HeroMove::Cast,aim);cooldown=cast.interval;hitIds.clear();
        if(cast.skill==0){swing=.192f;fx.sound.play(Cue::Slash);}
        if(cast.skill==1){fx.sound.play(Cue::Cast);for(int i=0;i<cast.count;++i){
            float angle=(i-(cast.count-1)*.5f)*14*DEG2RAD;bolts.push_back({pos,Vector2Rotate(aim,angle),1.6f,cast});}}
        if(cast.skill==2){nova=.22f;fx.sound.play(Cue::Cast);fx.burst(pos,SKYBLUE,16);
            for(auto& e:foes)if(near(pos,e.p,cast.radius)&&line(pos,e.p,1))damage(e,cast,build,fx,pos);}
    }
    void advanceBolts(float dt,Build& build,Impact& fx){
        std::erase_if(bolts,[&](Bolt& bolt){
            Vector2 next=Vector2Add(bolt.p,Vector2Scale(bolt.dir,165*dt));bolt.life-=dt;
            bool contact=!line(bolt.p,next,2);if(!contact)bolt.p=next;
            for(auto& e:foes)if(e.hp>0&&near(bolt.p,e.p,7))contact=true;
            if(contact){fx.sound.play(Cue::Blast);fx.burst(bolt.p,ORANGE,23);
                for(auto& e:foes)if(near(bolt.p,e.p,bolt.cast.radius)&&line(bolt.p,e.p,1))damage(e,bolt.cast,build,fx,bolt.p);}
            return contact||bolt.life<=0;
        });
    }
    inline static constexpr std::array<std::array<int,2>,4> steps{{{0,1},{0,-1},{1,0},{-1,0}}};
    std::array<int,207> routes()const{
        std::array<int,207> dist;dist.fill(-1);int first=yAt(pos.y)*23+xAt(pos.x);
        std::queue<int> queue;queue.push(first);dist[first]=0;
        while(!queue.empty()){int i=queue.front();queue.pop();for(auto [dx,dy]:steps){int x=i%23+dx,y=i/23+dy;
            if(wall(x,y))continue;int j=y*23+x;if(dist[j]>=0)continue;dist[j]=dist[i]+1;queue.push(j);}}return dist;
    }
    void updateFoes(PlayerStats& p,float dt,bool invulnerable,Build& build){
        auto dist=routes();for(auto& e:foes){if(e.ice>0)continue;float reach=e.boss?37:22,r=e.boss?6:4;e.timer-=dt;
            if(e.action==Action::Windup){if(e.timer<=0){if(arcHit(e.p,e.aim,pos,reach,e.boss?75:47)&&line(e.p,pos,1)){
                        if(invulnerable){rewardForEvade=true;dashWait=std::min(dashWait,.32f);}
                        else if(build.grade(1)!=2||build.roll(1,100)>22){
                            int incoming=std::max(1,e.atk-p.def);
                            if(build.grade(1)==1)incoming=std::max(1,incoming*incoming/(incoming+4));
                            int absorb=std::min(ward,incoming);ward-=absorb;wardClock=0;
                            p.hp=std::max(0,p.hp-incoming+absorb);hit=.15f;hero.play(HeroMove::Hurt,facing);}}
                    e.action=Action::Recovery;e.timer=e.boss?1.15f:.72f;}continue;}
            if(e.action==Action::Recovery){if(e.timer<=0)e.action=Action::Chase;continue;}
            if(near(e.p,pos,reach-4)&&line(e.p,pos,1)){e.aim=toward(e.p,pos,e.aim);e.action=Action::Windup;e.timer=e.boss?.9f:.58f;continue;}
            Vector2 target=pos;if(!line(e.p,pos,r)){int x=xAt(e.p.x),y=yAt(e.p.y);int best=dist[y*23+x];target=cell(x,y);
                for(auto [dx,dy]:steps){int nx=x+dx,ny=y+dy;if(wall(nx,ny))continue;int v=dist[ny*23+nx];
                    if(v>=0&&v<best){best=v;target=cell(nx,ny);}}if(!line(e.p,target,r))target=cell(x,y);}
            Vector2 next=Vector2MoveTowards(e.p,target,e.speed*dt*(e.chill>0?.55f:1.f));e.p=slide(e.p,Vector2Subtract(next,e.p),r);
        }
    }
    Outcome update(PlayerStats& p,const Input& in,float dt,Build& build,Impact& fx){
        time+=dt;
        if(hero.move==HeroMove::Fall){hero.tick(dt,{});return hero.elapsed>=.54f?Outcome::Fallen:Outcome::Running;}
        Vector2 before=pos;
        if(in.recall){collect(p,build,fx,foes.empty());return Outcome::Home;}
        openingNotice-=dt;dashWait-=dt;cooldown-=dt;hit-=dt;
        Vector2 dir=Vector2Normalize(in.move);bool moving=Vector2LengthSqr(dir)>0;
        if(moving)facing=dir;
        if(in.dash)rollBuffer=.14f;
        if(rollBuffer>0&&dashWait<=0){rollBuffer=0;rewardForEvade=false;fx.sound.play(Cue::Dash);fx.burst(pos,jade,10);dashDir=facing;hero.play(HeroMove::Roll,dashDir);dash=.17f;dashWait=.8f;swing=0;}
        rollBuffer=std::max(0.f,rollBuffer-dt);
        bool invulnerable=dash>.05f;
        if(dash>0){pos=slide(pos,Vector2Scale(dashDir,240*std::min(dt,dash)),4);dash-=dt;}
        else{pos=slide(pos,Vector2Scale(dir,p.spd*dt),4);
            if(in.attack&&cooldown<=0){aim=(in.mouseAttack||in.click)?toward(pos,in.mouse,facing):facing;facing=aim;castSkill(p,build,fx);}
            if(swing>0){
                float next=swing-dt;
                // Frames 2 and 3 of six are live, including a step across either boundary.
                if(next<.128f && swing>.064f)strike(build,fx);
                swing=next;
            }}
        if(in.drink&&p.potions&&p.hp<p.maxHp){--p.potions;p.hp=std::min(p.maxHp,p.hp+12);}
        advanceBolts(dt,build,fx);nova-=dt;
        for(auto& e:foes){e.ice-=dt;e.shock-=dt;e.chill-=dt;if(e.burn>0){e.burnClock+=std::min(dt,e.burn);e.burn-=dt;
            while(e.burnClock>=.5f){e.burnClock-=.5f;e.hp-=e.shock>0?2:1;fx.burst(e.p,ORANGE,3);}}else e.burnClock=0;}
        reap(p,build);
        wardClock+=dt;if(build.grade(1)!=3)ward=0;else if(wardClock>=3)ward=6;
        updateFoes(p,dt,invulnerable,build);if(!p.hp){hero.play(HeroMove::Fall,facing);return Outcome::Running;}
        hero.tick(dt,Vector2Subtract(pos,before));collect(p,build,fx,false);
        if(in.use){if(near(pos,cell(1,4),19)){collect(p,build,fx,foes.empty());return Outcome::Home;}
            if(floor==2&&!crestRead&&(near(pos,cell(20,3),19)||near(pos,cell(21,4),20))){crestRead=true;note="This seal matches your exile scroll. E at the gate to descend.";return Outcome::Running;}
            if(near(pos,cell(21,4),20)){if(foes.empty()){collect(p,build,fx,true);return mapMod?Outcome::Home:floor==3?Outcome::Ending:Outcome::Next;}note="The eastern gate is sealed while its guards live.";}}
        return Outcome::Running;
    }
    void draw(const PlayerStats& p,Impact& fx){
        BeginMode2D(fx.camera());
        ClearBackground(ink);Color stone=floor==1?Color{80,78,65,255}:floor==2?Color{58,59,68,255}:Color{64,51,77,255};
        for(int y=0;y<9;++y)for(int x=0;x<23;++x){Vector2 c=cell(x,y);int px=int(c.x)-10,py=int(c.y)-10;
            unsigned grain=moor::noise(x,y);
            DrawRectangle(px,py,20,20,ColorBrightness(stone,((x*7+y*3)%5-2)*.022f));
            for(int row=0;row<2;row++){
                int offset=(x+row+y)%2?5:14;
                DrawRectangle(px+offset,py+row*10,1,10,ColorBrightness(stone,-.11f));
                DrawRectangle(px,py+row*10,20,1,ColorBrightness(stone,-.09f));
            }
            DrawRectangle(px+int(grain%14),py+int((grain>>4)%16),3,1,ColorBrightness(stone,.1f));
            if(maps[floor-1][y][x]=='o'){
                DrawEllipse(px+11,py+15,9,4,moor::night);
                DrawRectangle(px+4,py+5,11,10,slate);
                DrawRectangle(px+5,py+5,2,9,moor::rock);
                DrawEllipse(px+9,py+4,7,3,moor::rock);
                DrawLine(px+7,py+3,px+10,py+5,moor::wood);continue;
            }
            if(wall(x,y)){DrawRectangle(px,py,20,19,ColorBrightness(stone,-.26f));DrawRectangle(px,py,20,4,ColorBrightness(stone,.18f));
                DrawLine(px+7,py+4,px+7,py+12,stone);DrawLine(px,py+12,px+18,py+12,stone);
                if(floor==1&&maps[0][y][x]=='o')DrawRectangle(px+1,py+3,9,4,{100,120,75,255});}}
        for(int i=0;i<(floor==2?1:4);++i){Vector2 c=cell(i%2?18:4,i<2?2:6);
            DrawCircleGradient(c,24+2*std::sin(time*7+i),Fade(floor==3?violet:gold,.38f),Fade(gold,0));
            if(floor==3){int xx=int(c.x),yy=int(c.y);
                for(int k=0;k<3;k++){int px=xx+(k-1)*5,ph=k==1?15:8;
                    moor::tri(px-3,yy,px,yy-ph,px+2,yy-2,violet);
                    moor::tri(px+2,yy-2,px,yy-ph,px+4,yy-5,{104,76,147,255});}}else{DrawRectangle(int(c.x)-1,int(c.y),3,7,ink);moor::lantern(int(c.x),int(c.y),time+i);}}
        if(floor==2){auto c=cell(20,3);crest(int(c.x)-5,int(c.y)-8);auto cart=cell(17,1);DrawRectangle(int(cart.x)-8,int(cart.y)-4,16,8,{85,70,62,255});}
        if(floor==3){auto c=cell(19,4);moor::engine(c,time,false);}
        gate(cell(1,4),jade,time);gate(cell(21,4),foes.empty()?violet:slate,time);
        fx.floor();
        for(auto& bolt:bolts)DrawCircleV(bolt.p,3,ORANGE);
        if(nova>0)DrawCircleLines(int(pos.x),int(pos.y),cast.radius*(1-nova/.22f),SKYBLUE);
        for(auto& d:drops){Color tier=rarityColors[d.gear.rarity];int h=14+d.gear.rarity*6;
            DrawRectangleGradientV(int(d.p.x)-2,int(d.p.y)-h,5,h,Fade(tier,0),tier);DrawCircleV(d.p,3,tier);DrawPoly({d.p.x+4,d.p.y+1},4,3,0,jade);}
        for(auto& e:foes){if(e.action==Action::Windup)arc(e.p,e.aim,e.boss?37:22,e.boss?75:47,rust);
            if(e.ice>0)DrawPolyLines(e.p,6,10,0,SKYBLUE);if(e.burn>0)DrawCircleV({e.p.x+4,e.p.y-9},2,ORANGE);if(e.shock>0)DrawLineV(e.p,{e.p.x+4,e.p.y-14},gold);
            moor::monster(e.p,floor,e.boss,e.flash>0?WHITE:e.chill>0?SKYBLUE:e.action==Action::Recovery?slate:floor==3?violet:rust,time);
            if(e.flash>0)--e.flash;
            if(e.boss){DrawRectangle(int(e.p.x)-5,int(e.p.y)-22,3,7,gold);DrawRectangle(int(e.p.x)+3,int(e.p.y)-22,3,7,gold);}
            int x=int(e.p.x)-10,y=int(e.p.y)-(e.boss?55:33);DrawRectangle(x,y,20,3,ink);DrawRectangle(x,y,20*e.hp/e.maxHp,3,gold);}
        hero.draw(pos);if(swing>.064f && swing<=.128f){arc(pos,aim,cast.radius,65,gold);auto dir=Vector2Rotate(aim,(1-2*(swing-.064f)/.064f)*65*DEG2RAD);DrawLineEx(pos,Vector2Add(pos,Vector2Scale(dir,32)),2,bone);}
        fx.air();
        if(openingNotice>0)DrawText("Opening +50%",int(pos.x)-28,int(pos.y)-50,10,gold);
        else if(rewardForEvade&&dashWait>0)DrawText("Evaded",int(pos.x)-15,int(pos.y)-50,10,jade);
        EndMode2D();
        hud(p,mapMod?"ROYAL SURVEY":names[floor-1]);if(ward)DrawText(TextFormat("Ward %d",ward),8,33,10,SKYBLUE);footer(foes.empty()?"Floor clear. E at the east gate, or T to return.":"Space  Strike    Shift  Dash    Q  Flask    T  Recall    E  Gate",note);
    }
};
}


