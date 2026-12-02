#pragma once
#include <raylib.h>
namespace hollow::rogue {
inline constexpr int width=17,height=42;
inline constexpr char pattern[height][width+1]={
    ".......ooo.......",
    "......oggggo.....",
    ".....ogGGgGgo....",
    "....ogGghhHhgo...",
    "....ogghHhshgo...",
    "....ogHshhhSho...",
    "...ogghsEskEho...",
    "...ogghsSkSsho...",
    "...ogghpppppho...",
    "...ogHhpPppHho...",
    "....oHhhppphHo...",
    "...ottHhggghHto..",
    "..otTTtHgggHttto.",
    "..ogttgHgggHgtgo.",
    ".ogGggghbwwbgGGgo",
    ".ogggotoPppooggoo",
    "..gggotobwwbgggg.",
    "..oggogggppggogo.",
    "..oggogggppggogo.",
    "..otTogggppggotTo",
    "..oggoPPpPPpPoggo",
    "..ogtoBbbBbbBotgo",
    "..otgoBBbpwbPogto",
    "..oggoBBbppPpogo.",
    "..ossoBBhPpPposso",
    "..oskobbhpPPposko",
    "...o.oggppPPgo.o.",
    ".....oggopPpgo...",
    ".....oggopPpgo...",
    ".....oggopPpgo...",
    ".....oggoopPgo...",
    ".....ogggooggo...",
    ".....oggg.oggo...",
    ".....oggg.oggo...",
    ".....otgg.otgo...",
    ".....obbg.obbo...",
    ".....ogbg.obgo...",
    ".....ogbg.obgo...",
    ".....ogbg.obgo...",
    ".....oggo.oggo...",
    "....obggo.oggbo..",
    "....ooooo.ooooo..",
};
inline constexpr char profile[12][width+1]={
    ".......ooo.......",
    "......ogGGgo.....",
    ".....ogGGgggo....",
    "....ogGggghHgo...",
    "....ogggghHshgo..",
    "....ogggghhSsho..",
    "...ogggghHsESho..",
    "...ogGgghHsksho..",
    "...ogggghHppppo..",
    "...ogGgghhPppo...",
    "....ogghHhpppo...",
    "....ohhHhhgggo...",
};
inline constexpr char back[12][width+1]={
    ".......ooo.......",
    "......ogGGgo.....",
    ".....ogGGgGgo....",
    "....ogGGgggggo...",
    "....ogGggggggo...",
    "....ogGggggggo...",
    "...ogGggggggggo..",
    "...oggggggggggo..",
    "...oggggggggGgo..",
    "...ogGgggggGggo..",
    "....ogghhhgggo...",
    "...ottHhhhhhHto..",
};
constexpr Color pigment(char key){
    switch(key){
    case '.':return {0,0,0,0};
    case 'o':return {31,29,37,255};
    case 'g':return {54,52,57,255};
    case 'G':return {73,71,75,255};
    case 't':return {81,81,90,255};
    case 'T':return {116,117,123,255};
    case 'h':return {70,46,39,255};
    case 'H':return {120,77,53,255};
    case 's':return {187,127,87,255};
    case 'S':return {226,168,116,255};
    case 'k':return {126,80,63,255};
    case 'E':return {242,197,143,255};
    case 'p':return {64,46,72,255};
    case 'P':return {104,73,110,255};
    case 'b':return {110,77,55,255};
    case 'B':return {142,102,70,255};
    case 'w':return {181,164,133,255};
    default:return {0,0,0,0};
    }
}
}
