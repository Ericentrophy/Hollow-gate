#include "CampaignSave.hpp"
#include "BuildMenu.hpp"
#include "CombatAndDungeon.hpp"
using namespace hollow;

static Input input(Rectangle dst){
    Input in;in.move={float((IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))-(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))),
                      float((IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN))-(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP)))};
    Vector2 m=GetMousePosition();if(dst.width>0&&dst.height>0&&CheckCollisionPointRec(m,dst)){
        in.mouse={(m.x-dst.x)*W/dst.width,(m.y-dst.y)*H/dst.height};in.click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);}
    in.use=IsKeyPressed(KEY_E);in.recall=IsKeyPressed(KEY_T);in.back=IsKeyPressed(KEY_ESCAPE);in.drink=IsKeyPressed(KEY_Q);
    in.mouseAttack=in.mouse.x>=0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT);in.attack=IsKeyDown(KEY_SPACE)||in.mouseAttack;in.dash=IsKeyPressed(KEY_LEFT_SHIFT)||IsKeyPressed(KEY_RIGHT_SHIFT);
    in.train=IsKeyPressed(KEY_U);in.advance=IsKeyPressed(KEY_ENTER);
    in.cycle=IsKeyPressed(KEY_RIGHT_BRACKET)-IsKeyPressed(KEY_LEFT_BRACKET);
    for(int i=0;i<5;++i)if(IsKeyPressed(KEY_ONE+i))in.choice=i;
    return in;
}
static void storyboard(int phase,float t,Vector2 traveler,const HeroFrames& hero){
    moor::sky(t,false);
    hero.draw(traveler);
    if(phase==0){DrawRectangle(192,38,75,90,bone);crest(218,60,2);}
    if(phase>=2){gate({446,140},violet,t);person({440-std::min(t,4.f)*5,146},rust);}
    if(phase==3)person({326,154},gold);
    const char* titles[]={"THE DECREE","THE EASTERN ROAD","THE HOLLOW GATE","A ROOM AT THE INN"};
    const char* lines[]={"Your banishment carries the royal crest. The castle gates close.","Beyond the last watchtower, a village keeps its lanterns lit.","A shade crosses the breach. The shutters close.","Mayor: Come inside, traveler. The inn has one room left."};
    DrawText(titles[phase],13,182,20,gold);DrawText(lines[phase],13,215,10,bone);DrawText(phase==1?"WASD / arrows: walk east to the village.   Esc: skip":phase==3?"Walk to the gold-cloaked mayor. E: speak.   Esc: skip":"E / Enter: advance     Esc: skip",13,248,10,jade);
}
int main(){
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);InitWindow(960,540,"BERNELLETUTU | The Hollow Gate");if(!IsWindowReady())return 1;
    SetWindowMinSize(W,H);SetExitKey(KEY_NULL);SetTargetFPS(60);
    ChangeDirectory(GetApplicationDirectory());
    auto canvas=LoadRenderTexture(W,H);if(!canvas.id){CloseWindow();return 2;}SetTextureFilter(canvas.texture,TEXTURE_FILTER_POINT);
    GameState state=GameState::IntroCutscene;VillageSystem village;CombatAndDungeon dungeon;PlayerStats player;
    Build build;BuildMenu book;Impact fx;fx.sound.init();
    bool fieldGuide=false;bool help=false;bool bookOpen=false,journal=false;int phase=0;float phaseTime=0,clock=0,toastTime=0;
    HeroFrames introHero;std::string toast;Vector2 traveler{65,154};build.sync(player,village.ranks);
    auto inform=[&](std::string text){toast=std::move(text);toastTime=3;};
    const std::filesystem::path savePath=std::filesystem::path(GetApplicationDirectory())/"hollow_gate.sav";
    while(!WindowShouldClose()){
        float dt=std::clamp(GetFrameTime(),0.f,.04f);clock+=dt;toastTime-=dt;
        int scale=std::max(1,std::min(GetScreenWidth()/W,GetScreenHeight()/H));
        Rectangle dst{float((GetScreenWidth()-W*scale)/2),float((GetScreenHeight()-H*scale)/2),float(W*scale),float(H*scale)};
        if(IsKeyPressed(KEY_F1))help=!help;
        Input in=input(dst);bool consumed=false;
        if(IsKeyPressed(KEY_F2)){fieldGuide=!fieldGuide;consumed=true;}
        if(fieldGuide && in.back){fieldGuide=false;consumed=true;}
        consumed|=fieldGuide;
        if(IsKeyPressed(KEY_M)){fx.sound.toggle();inform(fx.sound.muted?"Sound muted":"Sound on");}
        if(!consumed && IsKeyPressed(KEY_F9)){
            bool seal=false;if(CampaignSave::load(savePath,player,village,build,seal)){
                village.sealed=seal;state=GameState::VillageHub;book={};bookOpen=journal=false;fx.clear();inform("Checkpoint loaded at the inn.");
            }else inform("No valid checkpoint found.");consumed=true;
        }
        if(!consumed && IsKeyPressed(KEY_F5)){
            if(state==GameState::VillageHub&&village.room){
                inform(CampaignSave::write(savePath,player,village,build,village.sealed)?"Village checkpoint saved.":"Could not write checkpoint.");
            }else inform("Return to the village to save (T).");
        }
        bool playing=state==GameState::VillageHub||state==GameState::DungeonFloor;
        if(!consumed&&playing&&village.room&&IsKeyPressed(KEY_I)){bookOpen=!bookOpen;journal=false;book.drag=-1;fx.sound.play(Cue::Click);consumed=true;}
        if(!consumed&&playing&&village.room&&IsKeyPressed(KEY_J)){journal=!journal;bookOpen=false;consumed=true;}
        if(!consumed&&(bookOpen||journal)&&in.back){bookOpen=journal=false;consumed=true;}
        if(!consumed){
            if(bookOpen){if(book.update(build,in,player))fx.sound.play(Cue::Craft);}
            else if(!journal)switch(state){
            case GameState::IntroCutscene:{
                phaseTime+=dt; Vector2 before=traveler;
                if(phase==1||phase==3)traveler=Vector2Clamp(Vector2Add(traveler,Vector2Scale(Vector2Normalize(in.move),90*dt)),{12,147},{466,164});
                introHero.tick(dt,Vector2Subtract(traveler,before));
                bool advance=(phase==1?traveler.x>=300:phase==3?near(traveler,{326,154},23)&&in.use:in.use||in.advance||in.click);
                if(in.back||(advance&&phase==3)){state=GameState::VillageHub;fx.sound.play(Cue::Click);}
                else if(advance){++phase;phaseTime=0;}break;}
            case GameState::VillageHub:{
                if(in.use||in.click||in.choice>=0)fx.sound.play(Cue::Click);
                for(int i=0;i<4;++i){auto next=village.ranks;++next[i];village.projected[i]=build.stats(player.level,next)[i];}
                if(village.update(player,in,dt)){dungeon.enter(village.entry);
                    if(village.sealed){dungeon.mapMod=village.mapRoll;village.mapRoll=0;
                        for(auto& e:dungeon.foes){if(dungeon.mapMod==1)e.speed*=1.35f;else e.def+=2;}
                        dungeon.note="Clear the survey and leave through the east gate to earn another map.";}
                    state=GameState::DungeonFloor;fx.clear();}break;}
            case GameState::DungeonFloor:{
                if(in.choice>=0&&in.choice<3)build.chosenSkill=in.choice;
                float sim=fx.update(dt);if(sim<=0&&!in.recall){if(in.dash)dungeon.rollBuffer=.14f;break;}
                Outcome r=dungeon.update(player,in,sim,build,fx);
                if(dungeon.foes.empty())village.unlocked=std::max(village.unlocked,std::min(3,dungeon.floor+1));
                if(r==Outcome::Next){village.entry=dungeon.floor+1;dungeon.enter(village.entry);fx.clear();}
                if(r==Outcome::Ending){village.mapRoll=build.roll(1,2);village.sealed=true;state=GameState::EndingReveal;fx.sound.play(Cue::Unique);}
                if(r==Outcome::Home||r==Outcome::Fallen){
                    if(dungeon.mapMod&&dungeon.foes.empty()&&r==Outcome::Home)village.mapRoll=build.roll(1,2);
                    village.home(player);state=GameState::VillageHub;if(r==Outcome::Fallen)village.notice="The village watch brings you home. Health restored.";}
                break;}
            case GameState::EndingReveal:
                if(in.advance||in.use||in.back||in.recall){village.home(player);state=GameState::VillageHub;}break;
            }
        }
        build.sync(player,village.ranks);
        BeginTextureMode(canvas);
        if(state==GameState::IntroCutscene)storyboard(phase,phaseTime,traveler,introHero);
        if(state==GameState::VillageHub)village.draw(player,in,clock);
        if(state==GameState::DungeonFloor)dungeon.draw(player,fx);
        if(state==GameState::EndingReveal){moor::sky(clock,true);
            moor::pine(14,170,61,moor::night,moor::heath);
            DrawText("THE CROWN'S ENGINE",13,177,20,gold);DrawText("Your exile scroll and the engine bear the same royal seal.",13,204,10,bone);
            DrawText("You pull the keystone. Dawn reaches the village.",13,219,10,bone);DrawText("Enter  Return to the village",13,248,10,jade);}
        if(playing&&village.room&&help&&!bookOpen&&!journal&&village.panel<0){DrawRectangle(0,33,W,13,ink);
            DrawText(state==GameState::DungeonFloor?TextFormat("I Pack   J Quests   1-3 Skill: %s   M Sound",gemNames[build.resolve(player.atk).skill]):"I  Pack / Skills     J  Journal     F5  Save     F9  Load     M  Sound",8,34,10,jade);}
        if(bookOpen)book.draw(build,player);
        if(journal){ClearBackground(ink);DrawText("VILLAGE JOURNAL",12,13,18,gold);
            DrawText(TextFormat("Mayor: rebuild the border | %d of 7 projects",village.restored()),12,41,12,bone);
            DrawText(village.watchGoal(),12,60,10,gold);
            for(int i=1;i<10;++i){auto n=village.people[i];const char* action=n.status==QuestStatus::Accepted?(i==4?"Deliver 2 herbs":i==5?"Deliver 2 seals":"Deliver 3 materials"):n.status==QuestStatus::Completed?"Completed":"Visit to accept";
                if(!village.buildings[i].restored)action="Restore at town hall";else if(i==5&&player.level<5)action="Level 5 required";
                DrawText(TextFormat("%-12s   %-24s   Affinity %d",sites[i].name,action,n.affinity),12,68+17*i,10,bone);}
            DrawText("J / Esc  Close",12,245,10,jade);}
        if(toastTime>0){DrawRectangle(0,251,W,19,ink);DrawText(toast.c_str(),8,254,10,gold);}
        if(fieldGuide){
            ClearBackground(ink);DrawText("ROGUE FIELD GUIDE",12,8,18,gold);
            DrawText("F2 / Esc  Close",375,12,10,bone);
            const char* names[]={"Idle","Walk","Cleave","Cast","Roll","Hurt","Reach","Fall"};
            for(int i=0;i<8;i++){
                int x=12+(i%4)*117,y=34+(i/4)*58;
                HeroFrames preview;preview.play(HeroMove(i),{1,0});auto clip=HeroFrames::clip(preview.move);
                preview.elapsed=std::fmod(clock,clip.seconds*clip.frames+.22f);
                preview.draw({float(x+14),float(y+42)});DrawText(names[i],x+34,y+10,10,bone);
                DrawText(TextFormat("%d frames",clip.frames),x+34,y+24,10,jade);
            }
            DrawRectangle(12,154,88,108,{100,97,103,255});
            Camera2D closeup{{54,252},{0,0},0,2.15f};
            BeginMode2D(closeup);
            HeroFrames portrait;portrait.elapsed=std::fmod(clock,.96f);portrait.draw({0,0});
            EndMode2D();
            DrawText("THE EXILE",115,160,14,gold);
            DrawText("Cleave connects on frames 3 and 4.",115,184,10,bone);
            DrawText("Strike during recovery for +50% melee damage.",115,201,10,jade);
            DrawText("Evade a strike to recover your dodge sooner.",115,218,10,bone);
            DrawText("Space strikes forward. Left mouse aims.",115,235,10,bone);
        }
        EndTextureMode();BeginDrawing();ClearBackground(BLACK);DrawTexturePro(canvas.texture,{0,0,W,-H},dst,{},0,WHITE);EndDrawing();
    }
    UnloadRenderTexture(canvas);CloseWindow();return 0;
}


