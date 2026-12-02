#pragma once
#include "StatModifier.hpp"
#include <random>
#include <bit>
namespace hollow {
inline constexpr std::array<const char*,4> kinds{"Blade","Mail","Ring","Charm"};
inline constexpr std::array<const char*,4> rarityNames{"Normal","Magic","Rare","Unique"};
inline constexpr std::array<Color,4> rarityColors{bone,Color{122,155,230,255},gold,Color{235,133,76,255}};
inline constexpr std::array<int,4> widths{2,2,1,1}, heights{3,2,1,2};
inline constexpr std::array<const char*,6> orbNames{"Transmutation","Alteration","Alchemy","Chaos","Chromatic","Fusing"};
inline constexpr std::array<const char*,7> gemNames{"Cleave","Fireball","Frost Nova","Added Fire","Faster Attacks","Multi-Projectile","Area Burst"};
inline constexpr std::array<const char*,7> glyphs{"CL","FB","FN","+F","FA","MP","AB"};
inline constexpr std::array<int,7> gemColors{0,2,2,0,1,1,2};
inline constexpr std::array<Color,3> socketColors{rust,jade,Color{114,161,231,255}};
inline constexpr std::array<const char*,4> statNames{"HP","ATK","DEF","SPD"};
enum Tags : unsigned {Attack=1,Spell=2,Projectile=4,Area=8};
inline constexpr std::array<unsigned,7> tags{Attack|Area,Spell|Projectile|Area,Spell|Area,Attack|Spell,Attack,Projectile,Area};
struct Affix {int stat=1,mode=0,value=1;};
struct Gear {
    int kind=0,rarity=0,x=0,y=0,implicit=1;
    bool equipped=false;
    std::vector<Affix> affixes;
    std::array<int,7> colors=gemColors,gems{-1,-1,-1,-1,-1,-1,-1};
    int links=63;
};
struct Cast {int skill=0,damage=1,count=1;float radius=32,interval=.44f;bool fire=false,cold=false;};
struct Build {
    std::mt19937 rng{std::random_device{}()};
    std::vector<Gear> items;
    std::array<int,6> orbs{1,1,1,1,1,1};
    std::array<int,7> loose{};
    int passiveMask=1,chosenSkill=0;
    inline static constexpr std::array<const char*,7> nodes{"Exile","Iron Hand","Hard Edge","Executioner","Roadworn","Fleet Foot","Stone Skin"};
    inline static constexpr std::array<Affix,7> bonuses{{{0,0,0},{1,0,2},{1,1,25},{1,2,20},{0,0,8},{3,1,20},{2,0,2}}};
    inline static constexpr std::array<std::array<int,2>,7> edges{{{0,1},{1,2},{2,3},{3,4},{4,0},{0,5},{0,6}}};
    Build(){Gear g;g.equipped=true;for(int i=0;i<7;++i)g.gems[i]=i;items.push_back(g);}
    int roll(int low,int high){return std::uniform_int_distribution<int>(low,high)(rng);}
    void reroll(Gear& g){
        g.affixes.clear();if(g.rarity!=3){
            if(g.rarity==0)return;
            const int total=g.rarity==1?roll(1,2):roll(4,6);
            int prefixes=g.rarity==1?roll(total-1,1):roll(total-3,3);
            for(int side=0;side<2;++side){std::array<int,4> pool{0,1,2,3};std::shuffle(pool.begin(),pool.end(),rng);
                for(int j=0;j<(side?total-prefixes:prefixes);++j)g.affixes.push_back({pool[j],side,side?roll(8,22):roll(1,4)});}
            return;
        }
        static constexpr std::array<std::array<Affix,2>,4> signatures{{
            {{{1,2,18},{3,1,12}}}, {{{2,2,20},{0,0,4}}},
            {{{0,2,15},{1,0,3}}}, {{{3,2,15},{0,0,4}}}
        }};
        g.affixes.assign(signatures[g.kind].begin(),signatures[g.kind].end());
    }
    Gear generate(int rarity){Gear g;g.kind=roll(0,3);g.rarity=rarity;g.implicit=rarity==3?std::array{2,3,4,4}[g.kind]:roll(1,4);reroll(g);return g;}
    static const char* base(const Gear& g){
        if(g.rarity==3)return std::array{"Last Oath","Vesper Shroud","Ember Knot","Marsh Star"}[g.kind];
        static constexpr const char* names[4][4]={{"Watch knife","Ash sabre","Grave maul","Glass wand"},
            {"Watch plate","Scout leather","Ward weave","River mail"},{"Iron band","Heath band","Ash ring","Crown ring"},
            {"Path charm","Road token","Reed charm","Star charm"}};
        return names[g.kind][g.implicit-1];
    }
    struct Requirement {int attribute;int amount;};
    static Requirement requirement(const Gear& g){
        if(g.kind>=2)return {0,0};
        constexpr int types[2][4]={{1,0,0,2},{0,1,2,0}};
        constexpr int minimum[2][4]={{1,2,4,3},{2,2,3,1}};
        return {types[g.kind][g.implicit-1],minimum[g.kind][g.implicit-1]};
    }
    int attribute(int index,int level)const{
        const unsigned affinity=std::array{0b0001110u,0b0100000u,0b1010000u}[index];
        return 1+level+std::popcount(unsigned(passiveMask)&affinity);
    }
    int grade(int kind)const{int i=worn(kind);return i<0?0:items[i].implicit;}
    int worn(int kind)const{for(int i=0;i<int(items.size());++i)if(items[i].equipped&&items[i].kind==kind)return i;return -1;}
    bool fits(const Gear& g,int x,int y,int ignore=-1)const{
        if(x<0||y<0||x+widths[g.kind]>10||y+heights[g.kind]>6)return false;
        for(int i=0;i<int(items.size());++i){auto& h=items[i];if(i==ignore||h.equipped)continue;
            if(x<h.x+widths[h.kind]&&h.x<x+widths[g.kind]&&y<h.y+heights[h.kind]&&h.y<y+heights[g.kind])return false;}return true;
    }
    bool pack(Gear& g,int ignore=-1)const{
        for(int y=0;y<6;++y)for(int x=0;x<10;++x)if(fits(g,x,y,ignore)){g.x=x;g.y=y;g.equipped=false;return true;}return false;
    }
    bool take(Gear g){if(!pack(g))return false;items.push_back(g);return true;}
    bool equip(int i,int level){
        if(i<0||i>=int(items.size()))return false;auto& g=items[i];
        if(g.equipped)return pack(g,i);
        auto req=requirement(g);if(attribute(req.attribute,level)<req.amount)return false;
        int old=worn(g.kind);if(old>=0){items[old].equipped=false;items[old].x=g.x;items[old].y=g.y;}g.equipped=true;return true;
    }
    bool craft(int i,int orb){
        if(i<0||i>=int(items.size())||orb<0||orb>=6||!orbs[orb])return false;
        auto& g=items[i];
        if(orb>=4&&g.kind>=2)return false;
        if(orb<4){
            constexpr std::array<int,4> need{0,1,0,2},result{1,1,2,2};
            if(g.rarity!=need[orb])return false;g.rarity=result[orb];reroll(g);
        }else if(orb==4){for(int j=0;j<7;++j){g.colors[j]=roll(0,2);int gem=g.gems[j];
            if(gem>=0&&gemColors[gem]!=g.colors[j]){++loose[gem];g.gems[j]=-1;}}}
        else g.links=roll(0,63);
        --orbs[orb];return true;
    }
    bool socket(int item,int slot,int gem){
        if(item<0||item>=int(items.size())||slot<0||slot>=7||gem< -1||gem>=7)return false;
        auto& g=items[item];if(g.kind>=2)return false;if(gem>=0&&(g.colors[slot]!=gemColors[gem]||!loose[gem]))return false;
        if(g.gems[slot]>=0)++loose[g.gems[slot]];g.gems[slot]=gem;if(gem>=0)--loose[gem];return true;
    }
    bool adjacent(int node)const{for(auto [a,b]:edges)if((a==node&&(passiveMask&(1<<b)))||(b==node&&(passiveMask&(1<<a))))return true;return false;}
    int points(int level)const{return level+1-std::popcount(unsigned(passiveMask))+1;}
    bool allocate(int node,int level){
        if(node<=0||node>=7||!adjacent(node)||(passiveMask&(1<<node))||points(level)<=0)return false;
        passiveMask|=1<<node;return true;
    }
    std::array<int,4> stats(int level,std::array<int,4> ranks)const{
        std::array<int,4> result{30+(level-1)*2+ranks[0]*5,5+ranks[1],1+ranks[2],72+ranks[3]*4};
        std::array<std::vector<StatModifier>,4> mods;
        auto add=[&](Affix a){mods[a.stat].push_back({static_cast<ModifierType>(a.mode),double(a.value)});};
        for(auto& g:items)if(g.equipped){add({std::array{1,2,0,3}[g.kind],0,g.implicit});for(auto a:g.affixes)add(a);}
        for(int i=1;i<7;++i)if(passiveMask&(1<<i))add(bonuses[i]);
        for(int i=0;i<4;++i)result[i]=int(std::floor(finalStat(result[i],mods[i])+1e-8));return result;
    }
    void sync(PlayerStats& p,std::array<int,4> ranks)const{auto v=stats(p.level,ranks);p.maxHp=v[0];p.atk=v[1];p.def=v[2];p.spd=float(v[3]);p.hp=std::clamp(p.hp,0,p.maxHp);}
    Cast resolve(int atk)const{
        Cast c;c.damage=atk;
        auto weapon=[&](){
            if(c.skill==0){if(grade(0)==1)c.interval*=.86f;if(grade(0)==3){c.interval*=1.18f;c.damage+=3;}}
            return c;
        };
        for(auto& g:items)if(g.equipped&&g.kind<2)for(int i=0;i<7;++i)if(g.gems[i]==chosenSkill){
            c.skill=chosenSkill;c.fire=c.skill==1;c.cold=c.skill==2;
            c.radius=std::array{32.f,19.f,46.f}[c.skill];c.interval=std::array{.44f,.68f,.78f}[c.skill];
            int lo=i,hi=i;while(lo>0&&(g.links&(1<<(lo-1))))--lo;while(hi<6&&(g.links&(1<<hi)))++hi;
            unsigned linked=0;for(int j=lo;j<=hi;++j){int gem=g.gems[j];if(gem>=3&&(tags[gem]&tags[c.skill]))linked|=1u<<gem;}
            if(linked&8){c.fire=true;c.damage+=3;}if(linked&16)c.interval/=1.3f;
            if(linked&32){c.count=3;c.damage=std::max(1,c.damage*7/10);}if(linked&64)c.radius*=1.4f;return weapon();
        }
        return weapon(); // An unequipped active gem falls back to a basic sword swing.
    }
};
}

