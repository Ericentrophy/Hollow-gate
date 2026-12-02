#pragma once
#include "BuildSystem.hpp"
#include "HeroFrames.hpp"
#include "MoorArt.hpp"
namespace hollow {
struct Site {const char* name; Rectangle wall; Color roof;const char* lore;};
inline constexpr std::array<Site,11> sites{{
    {"Town Hall",{182,102,63,29},rust,"Mayor: The survey calls this a royal gate."},
    {"Village Inn",{272,127,54,29},gold,"Innkeeper: A courier once hid that same seal here."},
    {"Blacksmith",{391,104,58,29},rust,"Smith: Royal iron. I know those rivets."},
    {"Merchant",{340,202,56,29},violet,"Merchant: The court bought every map of the valley."},
    {"Alchemist",{526,231,68,29},jade,"Alchemist: Rift herbs grew here before the breach."},
    {"Adv. Guild",{437,51,65,30},slate,"Captain: We were ordered to avoid the gate."},
    {"Mill House",{510,312,48,29},gold,"Miller: The mill turns when the rift opens."},
    {"Cookhouse",{176,256,48,29},rust,"Cook: Royal riders ate here before the attack."},
    {"Mason",{336,296,48,29},slate,"Mason: The chamber was carved from inside."},
    {"Scribe",{113,173,48,29},violet,"Scribe: The exile order predates the breach."},
    {"Residence",{68,91,65,31},jade,"Your own home in the border village."}
}};
inline Vector2 door(int i){auto r=sites[i].wall;return {r.x+r.width/2,r.y+r.height+9};}
inline constexpr Vector2 villageGate{818,150};
struct VillageSystem {
    inline static constexpr std::array<int,7> projects{2,3,4,6,7,8,9};
    std::array<BuildingState,11> buildings{};
    std::array<NpcRecord,10> people{};
    bool room=false,training=false;
    int mapRoll=0;
    bool sealed=false;std::array<int,4> projected{};
    enum class Lantern { Offered, Searching, Carrying, Returned };
    Lantern lantern=Lantern::Offered;
    static constexpr Vector2 lostLamp{690,146};
    int panel=0,selected=0,entry=1,unlocked=1;
    Vector2 pos=door(0);HeroFrames hero;
    std::string notice="Mayor: The rift took seven buildings. Our inn has a spare room.";
    std::array<int,4> ranks{};
    VillageSystem(){for(int i:projects)buildings[i]={false,i<5?10:6,i<5?5:3};buildings[10].restored=false;}
    int restored()const{return int(std::count_if(projects.begin(),projects.end(),[&](int i){return buildings[i].restored;}));}
    int houses()const{int n=0;for(int i=6;i<=9;++i)n+=buildings[i].restored;return n;}
    int price(int base,int npc)const{return std::max(1,(base*(100-people[npc].affinity/4-houses()*2)+99)/100);}
    void home(PlayerStats& p){pos=door(1);hero={};training=false;panel=-1;p.hp=p.maxHp;notice="Back at the inn. Health restored.";}
    int nearby()const{for(int i=0;i<11;++i)if(near(pos,door(i),18))return i;return -1;}
    bool fits(Vector2 v)const{
        if(v.x<12||v.x>908||v.y<30||v.y>394)return false;
        if(std::abs(v.x-moor::river(int(v.y)))<20 && !moor::crossing(v.y))return false;
        for(auto& s:sites)if(CheckCollisionCircleRec(v,3,s.wall))return false;
        return true;
    }
    const char* watchGoal() const {
        switch(lantern){
        case Lantern::Offered: return "Visit the innkeeper about the missing watch light.";
        case Lantern::Searching: return "Watch light: cross the north bridge and search the far bank.";
        case Lantern::Carrying: return "Bring the watch light back to the innkeeper.";
        case Lantern::Returned: return "Watch light restored. Inn rests now provision three flasks.";
        }
        return "";
    }
    Vector2 watchWaypoint() const {
        bool farBank=pos.x>moor::river(int(pos.y));
        if((lantern==Lantern::Searching && !farBank)||(lantern==Lantern::Carrying && farBank))
            return {float(moor::river(140)+(farBank?-28:28)),140};
        return lantern==Lantern::Searching?lostLamp:door(1);
    }
    void drawBearing() const {
        Vector2 offset=Vector2Subtract(watchWaypoint(),pos);
        if(Vector2LengthSqr(offset)<18*18)return;
        Vector2 forward=Vector2Normalize(offset),right{-forward.y,forward.x};
        Vector2 hub{455,51},tip=Vector2Add(hub,Vector2Scale(forward,7));
        Vector2 base=Vector2Subtract(hub,Vector2Scale(forward,4));
        DrawCircleV(hub,10,ink);
        DrawLineEx(tip,Vector2Add(base,Vector2Scale(right,4)),2,gold);
        DrawLineEx(tip,Vector2Subtract(base,Vector2Scale(right,4)),2,gold);
    }
    int cost(int i)const{return std::array{6,10,8,5}[i]+ranks[i]*(i==1||i==2?3:2);}
    bool usesCoins(int i)const{return i==1||i==2;}
    void donate(PlayerStats& p,bool coin){
        auto& b=buildings[projects[selected]];if(b.restored)return;
        int& wallet=coin?p.coins:p.materials;int& paid=coin?b.paid:b.delivered;
        int amount=std::min({5,wallet,(coin?b.coins:b.mats)-paid});wallet-=amount;paid+=amount;
        notice="Donation credited.";
        if(b.paid==b.coins&&b.delivered==b.mats){b.restored=true;people[0].affinity+=10;p.gain(8);notice=std::string(sites[projects[selected]].name)+" restored.";
            if(restored()==7){buildings[10].restored=true;people[0].status=QuestStatus::Completed;notice="The mayor hands you the key to your residence.";}}
    }
    std::array<Option,5> options(const PlayerStats& p)const{
        std::array<Option,5> m{};
        if(training){
            std::array<int,4> values{p.maxHp,p.atk,p.def,int(p.spd)},delta{5,1,1,4};
            const char* names[]={"Max HP","ATK","DEF","SPD"};
            for(int i=0;i<4;++i)m[i]={TextFormat("%s %d -> %d | %d %s",names[i],values[i],projected[i],cost(i),usesCoins(i)?"coins":"materials"),(usesCoins(i)?p.coins:p.materials)>=cost(i)};
            return m;
        }
        if(panel==0){
            if(!room){m[0]={"Accept temporary room and defend the village"};return m;}
            m[0]={"Previous project"};m[1]={"Next project"};auto& b=buildings[projects[selected]];
            int c=std::min({5,p.coins,b.coins-b.paid}),r=std::min({5,p.materials,b.mats-b.delivered});
            m[2]={TextFormat("Donate %d coins",c),c>0};m[3]={TextFormat("Donate %d materials",r),r>0};return m;
        }
        if(!buildings[panel].restored||(panel==5&&p.level<5))return m;
        if(panel==1||panel==10)m[0]={"Rest and restore full HP"};
        if(panel==1){
            m[1]={"Open courtyard stat training"};
            if(sealed && !mapRoll)m[4]={"Collect a replacement survey map"};
        }
        if(panel==2)m[0]={"Open the smith's stat training"};
        if(panel==3){m[0]={TextFormat("Sell 1 material | +%d coins",3+people[3].affinity/20),p.materials>0};
            m[1]={TextFormat("Buy 1 potion | %d coins",price(8,3)),p.coins>=price(8,3)};}
        if(panel==4){m[0]={TextFormat("Buy 1 potion | %d coins",price(6,4)),p.coins>=price(6,4)};m[1]={"Brew a potion | 2 herbs",p.herbs>=2};}
        if(panel>=6&&panel<=9)m[0]={"Share a meal | +5 HP",p.hp<p.maxHp};
        if(panel<10){
            auto& n=people[panel];const char* item=panel==4?"herbs":panel==5?"shade seals":"materials";
            int need=panel==4||panel==5?2:3,have=panel==4?p.herbs:panel==5?p.seals:p.materials;
            std::string title=panel==4?"A Shortage of Herbs":panel==5?"Commission: two shade seals":"Supplies for the household";
            if(n.status==QuestStatus::Available)m[2]={"Accept: "+title};
            else if(n.status==QuestStatus::Accepted)m[2]={TextFormat("Deliver %d %s | +25 affinity, +%d coins",need,item,panel==5?22:12),have>=need};
            else m[2]={"Request completed",false};
            if((panel==3||panel==4)&&n.affinity>=50)m[4]={"Trusted stock: three potions | 12 coins",p.coins>=12};
            if(n.affinity>=25)m[3]={"Listen to the local story"};
        }
        if(panel==1 && lantern!=Lantern::Returned){
            if(lantern==Lantern::Offered)m[3]={"Ask about the missing watch light"};
            if(lantern==Lantern::Searching)m[3]={"East bridge: search the far bank",false};
            if(lantern==Lantern::Carrying)m[3]={"Hang light | 10 coins, 5 XP, better flask refill"};
        }
        return m;
    }
    void act(PlayerStats& p,int i){
        if(i<0||i>=5)return;auto choices=options(p);if(choices[i].text.empty()||!choices[i].enabled)return;
        if(training){(usesCoins(i)?p.coins:p.materials)-=cost(i);++ranks[i];if(i==0){p.maxHp+=5;p.hp+=5;}if(i==1)++p.atk;if(i==2)++p.def;if(i==3)p.spd+=4;notice="Training complete.";return;}
        if(panel==0){if(!room){room=true;people[0].status=QuestStatus::Accepted;notice="T recalls you to your room. The eastern gate is open.";}
            else if(i<2)selected=(selected+(i==0?6:1))%7;else donate(p,i==2);return;}
        if(i==2){auto& n=people[panel];if(n.status==QuestStatus::Available){n.status=QuestStatus::Accepted;notice="Request accepted. Look for supplies in the ruins.";}
            else{int& stock=panel==4?p.herbs:panel==5?p.seals:p.materials;stock-=panel==4||panel==5?2:3;
                n.affinity=std::min(100,n.affinity+25);n.status=n.affinity<100?QuestStatus::Available:QuestStatus::Completed;
                p.coins+=panel==5?22:12;p.gain(10);notice=sites[panel].lore;}return;}
        if(panel==1 && i==4){mapRoll=1;notice="The innkeeper marks a swift survey on your chart.";return;}
        if(i==4){p.coins-=12;p.potions+=3;notice="Field pack purchased.";return;}
        if(panel==1 && i==3 && lantern!=Lantern::Returned){
            if(lantern==Lantern::Offered){lantern=Lantern::Searching;notice="Innkeeper: My light fell beyond the east bridge.";}
            else if(lantern==Lantern::Carrying){lantern=Lantern::Returned;p.coins+=10;p.gain(5);
                people[1].affinity=std::min(100,people[1].affinity+15);notice="The lamp burns again. Inn rests now refill three flasks.";}
            return;
        }
        if(i==3){notice=sites[panel].lore;return;}
        if(panel==2||(panel==1&&i==1)){training=true;return;}
        if(panel==1||panel==10){p.hp=p.maxHp;int supply=lantern==Lantern::Returned?3:2;p.potions=std::max(supply,p.potions);notice=TextFormat("Rested. Full HP and at least %d flasks.",supply);return;}
        if(panel==3&&i==0){--p.materials;p.coins+=3+people[3].affinity/20;notice="Material sold.";return;}
        if(panel==3||panel==4){if(panel==4&&i==1)p.herbs-=2;else p.coins-=price(panel==3?8:6,panel);++p.potions;notice="Potion added.";return;}
        p.hp=std::min(p.maxHp,p.hp+5);notice="The family sets a place for you.";
    }
    bool update(PlayerStats& p,const Input& in,float dt){
        if(room&&in.recall){home(p);return false;}
        if(room&&nearby()==1&&in.train){training=!training;panel=training?1:-1;return false;}
        if(panel>=0){hero.tick(dt,{});if(room&&(in.back||in.use)){panel=-1;training=false;notice.clear();}else act(p,selection(in));return false;}
        Vector2 before=pos;Vector2 d=Vector2Scale(Vector2Normalize(in.move),p.spd*dt);
        if(fits({pos.x+d.x,pos.y}))pos.x+=d.x;if(fits({pos.x,pos.y+d.y}))pos.y+=d.y;hero.tick(dt,Vector2Subtract(pos,before));
        if(in.use && lantern==Lantern::Searching && near(pos,lostLamp,18)){
            lantern=Lantern::Carrying;hero.play(HeroMove::Reach,{1,0});notice="Watch light recovered. Return to the inn.";return false;
        }
        if(near(pos,villageGate,21)){entry=std::clamp(entry+in.cycle,1,unlocked);if(sealed&&mapRoll==0&&in.use)notice="Collect a new survey map at the inn.";return in.use&&room&&(!sealed||mapRoll>0);}
        if(in.use){panel=nearby();if(panel>=0)hero.play(HeroMove::Reach,{0,-1});notice.clear();}return false;
    }
    void draw(const PlayerStats& p,const Input& in,float t)const{
        int left=std::clamp(int(pos.x)-W/2,0,920-W);
        int top;
        // Allow the camera to see beyond map edges so boundary paths stay clear of the HUD.
        top=std::clamp(int(pos.y)-H/2,-34,416-H+30);
        Camera2D camera{{0,0},{float(left),float(top)},0,1};
        BeginMode2D(camera);
        moor::landscape(left,top,t);
        for(int by:{140,292}){
            int bank=moor::river(by);
            for(int sign:{-1,1})DrawLineEx({float(bank+sign*25),float(by)},
                {float(bank+sign*110),float(moor::trail(bank+sign*110))},14,moor::earth);
        }
        for(auto& site:sites){
            Vector2 d{site.wall.x+site.wall.width/2,site.wall.y+site.wall.height+4};
            DrawLineEx(d,{d.x+12,float(moor::trail(int(d.x)))},9,moor::earth);
        }
        struct Prop{int depth,kind,id;};
        std::vector<Prop> props;
        for(int i=0;i<11;i++){
            props.push_back({int(sites[i].wall.y+sites[i].wall.height),0,i});
            if(i<10&&buildings[i].restored)props.push_back({int(door(i).y)-1,1,i});
        }
        for(int i=0;i<110;i++){
            int x=moor::noise(i,42)%920,y=moor::noise(i,43)%416;
            if(x<left-24||x>left+W+24||y<top-6||y>top+H+55)continue;
            if(y>49&&y<355&&(x<682||std::abs(y-moor::trail(x))<34||near({float(x),float(y)},villageGate,45)))continue;
            bool overlaps=false;for(auto& site:sites)if(CheckCollisionCircleRec({float(x),float(y)},19,site.wall))overlaps=true;
            if(!overlaps&&std::abs(x-moor::river(y))>23)props.push_back({y,2,i});
        }
        constexpr Vector2 grove[]={{140,109},{128,113},{247,95},{254,91},{349,132},{352,127},{309,89},
            {186,220},{230,242},{398,262},{460,230},{467,238},{91,292},{530,176},{554,189},{715,236},{740,99}};
        for(int i=0;i<int(std::size(grove));i++)props.push_back({int(grove[i].y),5,i});
        props.push_back({int(pos.y),3,0});props.push_back({int(villageGate.y),4,0});
        std::stable_sort(props.begin(),props.end(),[](Prop a,Prop b){return a.depth<b.depth;});
        for(auto [y,kind,i]:props){
            if(kind==0){moor::house(sites[i].wall,i,buildings[i].restored,t);
                moor::yard(int(sites[i].wall.x),y+2,i,t);}
            if(kind==1)person({door(i).x+12,float(y)},sites[i].roof);
            if(kind==2)moor::pine(moor::noise(i,42)%920,y,25+i%21,moor::night,{47,64,59,255});
            if(kind==3)hero.draw(pos);
            if(kind==5)moor::pine(int(grove[i].x),y,29+i%10,moor::night,{58,76,66,255});
            if(kind==4){DrawEllipse(818,153,26,7,moor::rock);
                for(int side:{-1,1})for(int j=0;j<4;j++)DrawRectangle(815+side*(16-j/2),146-j*7,7,6,slate);
                if(!sealed||mapRoll)gate(villageGate,violet,t);}
        }
        for(auto [x,y]:{std::pair{400,178},std::pair{570,166},std::pair{675,146}}){
            DrawRectangle(x,y-12,2,13,moor::wood);DrawRectangle(x-6,y-13,16,5,moor::beam);
            DrawText(">",x+3,y-15,10,bone);
        }
        int close=nearby();
        if(close>=0 && panel<0){Vector2 d=door(close);int width=MeasureText(sites[close].name,10);
            DrawRectangle(int(d.x)-width/2-3,int(d.y)-51,width+6,13,ink);
            DrawText(sites[close].name,int(d.x)-width/2,int(d.y)-50,10,bone);}
        if(lantern==Lantern::Searching)moor::lantern(int(lostLamp.x),int(lostLamp.y)-4,t);
        if(lantern==Lantern::Returned){auto d=door(1);moor::lantern(int(d.x)-12,int(d.y)-18,t);}
        EndMode2D();
        hud(p,pos.x>675?"THE EASTERN WATCH":pos.x>532?"FERRYMAN'S CROSSING":"BORDER VILLAGE");
        const char* hint=close>=0?TextFormat("E  Visit %s",sites[close].name):"East road: cross the river to reach the Hollow Gate.";
        if(close==1)hint="E  Visit inn    U  Train";
        if(near(pos,villageGate,21))hint=TextFormat("[ / ]  Select floor %d of %d     E  Enter gate",entry,unlocked);
        if(sealed&&near(pos,villageGate,21))hint=mapRoll?TextFormat("E  Spend survey map | %s foes | double materials",mapRoll==1?"Swift":"Armoured"):"Collect a replacement survey map at the inn.";
        if(lantern==Lantern::Searching && near(pos,lostLamp,18))hint="E  Recover the watch light";
        bool tracking=room && panel<0 && lantern!=Lantern::Returned;
        if(tracking)drawBearing();
        footer(hint,tracking?watchGoal():notice);
        if(panel>=0){std::string detail;auto& b=buildings[projects[selected]];
            if(training)detail="Coin and material costs apply once per purchase.";
            else if(panel==0&&room)detail=TextFormat("%s | Coins %d/%d  Materials %d/%d | %d/7 rebuilt",sites[projects[selected]].name,b.paid,b.coins,b.delivered,b.mats,restored());
            else if(panel==0)detail="Stay at the inn, then help us rebuild.";
            else if(!buildings[panel].restored)detail=panel==10?"Rebuild all seven establishments to claim your home.":"Ruined. Fund this project at Town Hall.";
            else if(panel==5&&p.level<5)detail="Official commissions open at level 5.";
            else if(panel<10)detail=TextFormat("%s | Affinity %d/100 | Houses %d/4",people[panel].affinity>=100?"Friend of the Village":people[panel].affinity>=50?"Trusted":people[panel].affinity>=25?"Acquaintance":"Stranger",people[panel].affinity,houses());
            else detail=sites[panel].lore;
            menu(training?"STAT TRAINING":sites[panel].name,detail,options(p),in.mouse);}
    }
};
}

