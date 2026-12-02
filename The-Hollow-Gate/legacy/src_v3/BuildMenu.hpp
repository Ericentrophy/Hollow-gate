#pragma once
#include "BuildSystem.hpp"
namespace hollow {
struct BuildMenu {
    int page=0,item=0,gem=0,drag=-1,gx=0,gy=0,inspected=0; Vector2 origin{};bool moved=false;
    std::string note;
    static Rectangle tile(int x,int y,int w=1,int h=1){return {12.f+x*16,62.f+y*16,w*16.f,h*16.f};}
    static Rectangle slot(int i){return {191,62.f+i*24,88,20};}
    static bool over(Vector2 m,Rectangle r){return CheckCollisionPointRec(m,r);}
    inline static constexpr std::array<Vector2,7> nodes{{{232,111},{156,82},{83,65},{72,139},{160,170},{340,75},{346,154}}};
    void packInput(Build& b,Vector2 m,bool click,int level){
        if(click){for(int i=0;i<int(b.items.size());++i){auto& g=b.items[i];auto r=g.equipped?slot(g.kind):tile(g.x,g.y,widths[g.kind],heights[g.kind]);
            if(over(m,r)){item=drag=i;origin=m;moved=false;gx=g.equipped?0:int((m.x-r.x)/16);gy=g.equipped?0:int((m.y-r.y)/16);break;}}}
        if(drag>=0){if(Vector2Distance(m,origin)>3)moved=true;
            if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){auto& g=b.items[drag];bool ok=false;
                if(moved&&over(m,tile(0,0,10,6))){int x=int((m.x-12)/16)-gx,y=int((m.y-62)/16)-gy;
                    if(b.fits(g,x,y,drag)){g.x=x;g.y=y;g.equipped=false;ok=true;}}
                else if(!moved||over(m,slot(g.kind)))ok=b.equip(drag,level);
                note=ok?"Equipment updated.":"Check pack space, slot and attribute requirement.";drag=-1;}}
    }
    bool update(Build& b,const Input& in,PlayerStats& player){
        bool crafted=false;Vector2 m=in.mouse;
        if(IsKeyPressed(KEY_TAB))page=(page+1)%3;
        if(in.click&&m.y>=7&&m.y<29&&m.x>=9&&m.x<318){page=int((m.x-9)/103);drag=-1;return false;}
        item=std::clamp(item,0,int(b.items.size())-1);
        if(page==0){packInput(b,m,in.click,player.level);
            if(IsKeyPressed(KEY_X)&&drag<0&&!b.items[item].equipped&&b.items.size()>1){
                for(int gemId:b.items[item].gems)if(gemId>=0)++b.loose[gemId];
                player.materials+=1+b.items[item].rarity;b.items.erase(b.items.begin()+item);
                item=std::min(item,int(b.items.size())-1);note="Salvaged for materials; socketed gems returned.";
            }
            if(IsKeyPressed(KEY_LEFT))item=(item+int(b.items.size())-1)%int(b.items.size());
            if(IsKeyPressed(KEY_RIGHT))item=(item+1)%int(b.items.size());
            for(int i=0;i<6;++i)if(IsKeyPressed(KEY_ONE+i)){
                crafted=b.craft(item,i);note=crafted?"Orb applied.":"Check orb stock and item rarity.";}}
        if(page==1){auto& g=b.items[item];if(g.kind>=2)return crafted;if(in.click){
            if(m.y>=58&&m.y<80&&m.x>=10&&m.x<465){gem=std::min(6,int((m.x-10)/65));note=gemNames[gem];}
            for(int i=0;i<7;++i){Vector2 c{36.f+67*i,120};
                if(near(m,c,15)){if(g.gems[i]==gem&&gem<3){b.chosenSkill=gem;note="Active skill selected.";}
                    else if(b.socket(item,i,gem))note="Gem socketed.";
                    else note="Remove the gem first or check color and stock.";}
                if(i<6&&over(m,{c.x+18,112,31,16}))note="Use a Fusing orb on the Pack page to reroll links.";}}
            if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))for(int i=0;i<7;++i)if(near(m,{36.f+67*i,120},15))b.socket(item,i,-1);}
        if(page==2)for(int i=0;i<7;++i)if(near(m,nodes[i],13)){inspected=i;if(in.click)note=b.allocate(i,player.level)?"Passive allocated.":"Needs a point and an adjacent node.";}
        return crafted;
    }
    void draw(const Build& b,const PlayerStats& p)const{
        ClearBackground(ink);for(int i=0;i<3;++i){DrawRectangle(9+103*i,7,99,22,i==page?slate:Color{50,45,54,255});
            DrawText(std::array{"PACK / ORBS","SOCKETS","PASSIVES"}[i],15+103*i,13,10,i==page?gold:bone);}
        DrawText("I / Esc  Close",376,13,10,bone);auto& g=b.items[item];
        if(page==0){
            DrawText("10 x 6 PACK",12,45,10,gold);DrawText("WORN",191,45,10,gold);
            for(int y=0;y<6;++y)for(int x=0;x<10;++x)DrawRectangleLinesEx(tile(x,y),1,slate);
            for(int k=0;k<4;++k){DrawRectangleLinesEx(slot(k),1,slate);DrawText(kinds[k],196,68+24*k,10,bone);}
            for(int i=0;i<int(b.items.size());++i){auto& a=b.items[i];auto r=a.equipped?slot(a.kind):tile(a.x,a.y,widths[a.kind],heights[a.kind]);
                Color c=rarityColors[a.rarity];DrawRectangleRec(r,ColorBrightness(c,-.62f));DrawRectangleLinesEx(r,i==item?2:1,i==item?WHITE:c);
                DrawText(a.equipped?kinds[a.kind]:std::array{"W","A","R","C"}[a.kind],int(r.x)+3,int(r.y)+4,10,c);}
            DrawText(TextFormat("%s %s",rarityNames[g.rarity],Build::base(g)),291,48,12,rarityColors[g.rarity]);
            DrawText(TextFormat("Base +%d %s",g.implicit,statNames[std::array{1,2,0,3}[g.kind]]),291,68,10,bone);
            const char* profile=g.kind==0?std::array{"Quick cleave","Balanced blade","Heavy cleave","18% critical chance"}[g.implicit-1]:
                g.kind==1?std::array{"Physical mitigation","22% evade chance","6 recharging ward","Balanced mail"}[g.implicit-1]:"Socketless jewellery";
            DrawText(profile,291,81,10,jade);
            auto req=Build::requirement(g);
            if(req.amount)DrawText(TextFormat("%s %d / %d",std::array{"STR","DEX","INT"}[req.attribute],b.attribute(req.attribute,p.level),req.amount),291,203,10,b.attribute(req.attribute,p.level)>=req.amount?jade:rust);
            int y=95;for(auto a:g.affixes){DrawText(TextFormat("%s +%d%s %s %s",a.mode?"Suffix":"Prefix",a.value,a.mode?"%":"",a.mode==1?"increased":a.mode==2?"more":"flat",statNames[a.stat]),291,y,10,bone);y+=12;}
            for(int i=0;i<6;++i)DrawText(TextFormat("%d %s x%d",i+1,orbNames[i],b.orbs[i]),12+155*(i%3),174+16*(i/3),10,gold);
            DrawText("Click: equip/pack  Drag: place  Arrows: inspect  1-6: orb  X: salvage",12,214,10,jade);
        }else if(page==1){
            if(g.kind>=2){DrawText("Jewellery grants its base stat and rolled mods.",12,88,12,bone);DrawText("Select a weapon or armour to use sockets.",12,112,10,jade);return;}
            DrawText(TextFormat("Sockets of %s %s | select item on Pack page",rarityNames[g.rarity],kinds[g.kind]),11,39,10,gold);
            for(int i=0;i<7;++i){DrawRectangle(10+65*i,58,60,22,i==gem?slate:Color{51,45,55,255});
                DrawText(TextFormat("%s x%d",glyphs[i],b.loose[i]),14+65*i,64,10,socketColors[gemColors[i]]);}
            for(int i=0;i<6;++i){int x=36+i*67;DrawLineEx({float(x),120},{float(x+67),120},3,(g.links&(1<<i))?gold:slate);
                DrawText((g.links&(1<<i))?"+":"-",x+31,112,10,bone);}
            for(int i=0;i<7;++i){int x=36+i*67;DrawCircle(x,120,15,socketColors[g.colors[i]]);DrawCircle(x,120,11,ink);
                if(g.gems[i]>=0)DrawText(glyphs[g.gems[i]],x-7,115,10,bone);}
            DrawText(gemNames[gem],12,149,14,gold);
            const char* desc[]={"A melee arc directed by movement or mouse.","A projectile ignites enemies in its blast.","A cold ring chills; repeat hits can freeze.","Adds fire damage and ignite to linked attacks or spells.","Linked attacks recover 30% faster.","Linked projectiles split into three at 70% damage.","Extends linked skills' area radius by 40%."};
            DrawText(desc[gem],12,169,10,bone);DrawText("Choose a gem above, click a matching socket. Right-click removes.",12,192,10,jade);
            DrawText("Fusing orbs reroll links. Only worn items grant skills.",12,209,10,jade);
        }else{DrawText(TextFormat("%d points | Earn one per level",b.points(p.level)),10,39,10,gold);
            for(auto [a,c]:b.edges)DrawLineEx(nodes[a],nodes[c],2,(b.passiveMask&(1<<a))&&(b.passiveMask&(1<<c))?gold:slate);
            for(int i=0;i<7;++i){DrawCircleV(nodes[i],10,b.passiveMask&(1<<i)?gold:b.adjacent(i)?jade:slate);DrawCircleV(nodes[i],6,ink);
                DrawText(b.nodes[i],int(nodes[i].x)-MeasureText(b.nodes[i],10)/2,int(nodes[i].y)+12,10,bone);}
            auto a=b.bonuses[inspected];DrawText(TextFormat("%s: +%d%s %s %s",b.nodes[inspected],a.value,a.mode?"%":"",a.mode==2?"more":a.mode==1?"increased":"flat",statNames[a.stat]),10,208,10,gold);}
        DrawText(note.c_str(),10,235,10,jade);DrawText(TextFormat("ATK %d   DEF %d   HP %d/%d   SPD %.0f   Skill: %s",p.atk,p.def,p.hp,p.maxHp,p.spd,gemNames[b.chosenSkill]),10,254,10,bone);
    }
};
}

