#pragma once
#include "VillageSystem.hpp"
#include "BuildSystem.hpp"
#include <filesystem>
#include <fstream>
#include <cstdint>
#include <stdexcept>
namespace hollow {
struct CampaignSave {
    static constexpr uint32_t magic=0x47575448,version=3;
    std::vector<unsigned char> bytes;size_t cursor=0;bool reading=false;
    static void check(bool ok){if(!ok)throw std::runtime_error("Invalid or incomplete save.");}
    void word(uint32_t& value){if(reading){check(cursor+4<=bytes.size());value=0;
            for(int s=0;s<32;s+=8)value|=uint32_t(bytes[cursor++])<<s;}
        else for(int s=0;s<32;s+=8)bytes.push_back(static_cast<unsigned char>(value>>s));}
    void integer(int& x,int min=0,int max=10000000){uint32_t u=std::bit_cast<uint32_t>(x);word(u);x=std::bit_cast<int>(u);check(x>=min&&x<=max);}
    void flag(bool& b){int v=b;integer(v,0,1);b=v!=0;}
    static uint32_t crc(const std::vector<unsigned char>& b){uint32_t c=~0u;for(auto v:b){c^=v;for(int k=0;k<8;++k)c=(c>>1)^((c&1)?0xedb88320u:0u);}return ~c;}
    void data(PlayerStats& p,VillageSystem& v,Build& b,bool& sealed){
        for(int* n:{&p.hp,&p.level,&p.exp,&p.potions,&p.coins,&p.materials,&p.herbs,&p.seals})integer(*n);
        check(p.level>=1&&p.level<=10000);flag(v.room);flag(sealed);integer(v.entry,1,3);integer(v.unlocked,1,3);check(v.entry<=v.unlocked);
        for(auto& n:v.ranks)integer(n,0,10000);
        for(auto& h:v.buildings){flag(h.restored);integer(h.paid,0,h.coins);integer(h.delivered,0,h.mats);}
        for(auto& n:v.people){integer(n.affinity,0,100);int st=int(n.status);integer(st,0,2);n.status=QuestStatus(st);}
        for(auto& n:b.orbs)integer(n);for(auto& n:b.loose)integer(n);
        integer(b.passiveMask,1,127);integer(b.chosenSkill,0,2);check(b.passiveMask&1);
        int count=int(b.items.size());integer(count,1,64);if(reading)b.items.resize(count);
        for(auto& g:b.items){integer(g.kind,0,3);integer(g.rarity,0,3);integer(g.x,0,9);integer(g.y,0,5);integer(g.implicit,1,4);flag(g.equipped);
            int n=int(g.affixes.size());integer(n,0,6);if(reading)g.affixes.resize(n);
            for(auto& a:g.affixes){integer(a.stat,0,3);integer(a.mode,0,2);integer(a.value,1,30);}
            for(int i=0;i<7;++i){integer(g.colors[i],0,2);integer(g.gems[i],-1,6);if(g.gems[i]>=0)check(gemColors[g.gems[i]]==g.colors[i]);}integer(g.links,0,63);}
        for(int i=0;i<count;++i){auto& g=b.items[i];check(g.equipped?b.worn(g.kind)==i:b.fits(g,g.x,g.y,i));}
        check(b.points(p.level)>=0);b.sync(p,v.ranks);
    }
    static bool write(const std::filesystem::path& path,PlayerStats p,VillageSystem v,Build b,bool sealed){
        try{CampaignSave body;body.data(p,v,b,sealed);int quest=int(v.lantern);body.integer(quest,0,3);body.integer(v.mapRoll,0,2);CampaignSave file;uint32_t m=magic,ver=version,n=uint32_t(body.bytes.size()),hash=crc(body.bytes);
            file.word(m);file.word(ver);file.word(n);file.word(hash);file.bytes.insert(file.bytes.end(),body.bytes.begin(),body.bytes.end());
            auto stage=path;stage+=".tmp";
            std::ofstream out(stage,std::ios::binary|std::ios::trunc);out.write(reinterpret_cast<const char*>(file.bytes.data()),file.bytes.size());out.close();check(bool(out));
            std::filesystem::rename(stage,path);return true;
        }catch(const std::exception&){return false;}
    }
    static bool load(const std::filesystem::path& path,PlayerStats& player,VillageSystem& village,Build& build,bool& gate){
        try{std::ifstream in(path,std::ios::binary|std::ios::ate);auto size=in.tellg();check(size>=16&&size<=1048576);in.seekg(0);
            CampaignSave file;file.reading=true;file.bytes.resize(size_t(size));in.read(reinterpret_cast<char*>(file.bytes.data()),size);check(bool(in));
            uint32_t m=0,ver=0,n=0,h=0;file.word(m);file.word(ver);file.word(n);file.word(h);check(m==magic&&(ver>=1&&ver<=version)&&n==file.bytes.size()-16);
            CampaignSave body;body.reading=true;body.bytes.assign(file.bytes.begin()+16,file.bytes.end());check(crc(body.bytes)==h);
            PlayerStats p;VillageSystem v;Build b;bool sealed=false;body.data(p,v,b,sealed);if(ver>=2){int quest=0;body.integer(quest,0,3);v.lantern=VillageSystem::Lantern(quest);}if(ver>=3)body.integer(v.mapRoll,0,2);else{
                if(sealed)v.mapRoll=1;
                for(auto& g:b.items)if(g.kind>=2)for(auto& gem:g.gems)if(gem>=0){++b.loose[gem];gem=-1;}
            }
            check(body.cursor==body.bytes.size());
            v.pos=door(1);v.panel=v.room?-1:0;v.notice="Checkpoint loaded.";player=p;village=std::move(v);build=std::move(b);gate=sealed;return true;
        }catch(const std::exception&){return false;}
    }
};
}

