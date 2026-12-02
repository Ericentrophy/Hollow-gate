#pragma once
#include "GameTypes.hpp"
#include <span>
namespace hollow {
enum class ModifierType {Flat,Increased,More};
struct StatModifier {ModifierType type;double value;};
inline double finalStat(double base,std::span<const StatModifier> mods){
    double flat=0,increased=0,more=1;
    for(auto m:mods)switch(m.type){
        case ModifierType::Flat:flat+=m.value;break;
        case ModifierType::Increased:increased+=m.value;break;
        case ModifierType::More:more*=std::max(0.,1+m.value/100);break;
    }
    return std::max(0.,base+flat)*std::max(0.,1+increased/100)*more;
}
}

