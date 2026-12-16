#include "TowerDefenseHUD.h"
#include "TowerDefensePalette.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundWaveProcedural.h"

using namespace TDArt;
namespace TDView {
const TCHAR* Names[]={TEXT("씨앗"),TEXT("베리"),TEXT("서리"),TEXT("번개"),TEXT("독꿀"),TEXT("블록")};
const TCHAR* Tips[]={TEXT("빠른 단일 공격"),TEXT("주변까지 폭발 피해"),TEXT("범위 내 이동 속도 47% 감소"),TEXT("최대 3~5마리 연쇄 공격"),TEXT("3.2초간 지속 피해"),TEXT("무료로 길을 바꾸고 위에 타워를 설치하세요")};
constexpr uint32 Deep=0x202941,MutedInk=0x586383,Paper=0xFFFFF6;
static FString GoldShortfall(int cost,int gold){
    return FString::Printf(TEXT("필요 %d G   ·   보유 %d G   ·   %d G 부족"),cost,gold,cost-gold);
}
}
void ATowerDefenseHUD::Box(float x,float y,float w,float h,uint32 color,float radius,float alpha)
{
    FLinearColor ink=Ink(color);ink.A=alpha;
    const float r=FMath::Min(radius,FMath::Min(w,h)*.5f);
    if(r<=0){DrawRect(ink,DX+x*ScaleUI,DY+y*ScaleUI,w*ScaleUI,h*ScaleUI);return;}
    TArray<FCanvasUVTri> tris;
    FVector2D mid(DX+(x+w*.5f)*ScaleUI,DY+(y+h*.5f)*ScaleUI);
    FVector2D last=mid,first=mid;
    for(int j=0;j<=24;++j){
        int k=(j%24)/6;
        float a=(k+j%6*.2f)*PI*.5f;
        FVector2D next(DX+(x+(k==0||k==3?w-r:r)+r*FMath::Cos(a))*ScaleUI,
                       DY+(y+(k<=1?h-r:r)+r*FMath::Sin(a))*ScaleUI);
        if(!j)first=next;
        else {
            FCanvasUVTri t;
            t.V0_Pos=mid;t.V1_Pos=last;t.V2_Pos=j==24?first:next;
            t.V0_UV=t.V1_UV=t.V2_UV=FVector2D(.5,.5);
            t.V0_Color=t.V1_Color=t.V2_Color=ink;tris.Add(t);
        }
        last=next;
    }
    if(alpha<1.f && White && White->GetResource()){
        FCanvasTriangleItem item(tris,White->GetResource());
        item.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(item);
    }else Canvas->K2_DrawTriangle(White,MoveTemp(tris));
}
void ATowerDefenseHUD::Line(float x,float y,float u,float v,float width,uint32 color){
    DrawLine(DX+x*ScaleUI,DY+y*ScaleUI,DX+u*ScaleUI,DY+v*ScaleUI,Ink(color),width*ScaleUI);
}
void ATowerDefenseHUD::Label(float x,float y,const FString& msg,float size,uint32 color,bool center)
{
    float h=FMath::Max(1.,Canvas->K2_TextSize(Face,TEXT("Ag"),FVector2D(1,1)).Y);
    float f=ScaleUI*size/h;
    Canvas->K2_DrawText(Face,msg,FVector2D(DX+x*ScaleUI,DY+y*ScaleUI),FVector2D(f,f),Ink(color),0,FLinearColor::Transparent,FVector2D::ZeroVector,center,true,false);
}
void ATowerDefenseHUD::DrawAnnouncements()
{
    using namespace TDView;
    // Rasterize at the displayed size so large digits stay crisp.
    auto title=[&](float x,float y,const FString& text,float points,uint32 color,float alpha,bool center=true){
        FLinearColor ink=Ink(color);ink.A=alpha;
        FSlateFontInfo font=Face->GetLegacySlateFontInfo();
        font.FontObject=Face.Get();
        font.Size=FMath::Max(1.f,points*ScaleUI);
        font.TypefaceFontName=TEXT("Bold");
        FCanvasTextItem item(FVector2D(DX+x*ScaleUI,DY+y*ScaleUI),FText::FromString(text),font,ink);
        item.bCentreX=center;
        item.bCentreY=true;
        Canvas->DrawItem(item);
    };
    if(G.running && WaveIntroFor>0){
        const float enter=FMath::SmoothStep(0.f,.18f,WaveIntroDuration-WaveIntroFor);
        const float leave=FMath::SmoothStep(0.f,.38f,WaveIntroFor);
        const float a=enter*leave;
        const float y=450.f+26.f*(1.f-enter)-32.f*(1.f-leave);
        const uint32 accent=G.wave%5==0?Pink:Mint;
        Box(601,y-54,398,119,Deep,49,a*.96f);
        Box(601,y-61,398,119,Navy,49,a);
        for(int i:{-1,1}){
            Box(793+i*173,y-9,14,14,accent,7,a);
            Box(786+i*224,y-7,28,10,accent,5,a);
            Box(795+i*253,y-7,10,10,Paper,5,a);
        }
        title(739,y,TEXT("WAVE"),46,Paper,a);
        title(895,y-2,FString::Printf(TEXT("%02d"),G.wave),64,Yellow,a);
    }
    if(NoticeFor>0 && !NoticeDetail.IsEmpty()){
        const float a=FMath::SmoothStep(0.f,.28f,NoticeFor);
        const float y=151.f-12.f*(1.f-a);
        Box(505,y-46,590,96,Deep,28,a);
        Box(505,y-51,590,96,Navy,28,a);
        Box(528,y-28,50,50,Pink,25,a);
        title(553,y-4,TEXT("!"),26,Paper,a);
        title(600,y-20,Notice,19.5f,Paper,a,false);
        title(600,y+16,NoticeDetail,15.5f,Yellow,a,false);
    }
}
FVector2D ATowerDefenseHUD::Screen(Point p,float height) const
{
    FVector2D xy;
    PlayerOwner->ProjectWorldLocationToScreen(W(p,height),xy,true);
    return (xy-FVector2D(DX,DY))/ScaleUI;
}
void ATowerDefenseHUD::Icon(int i,float x,float y,float s)
{
    uint32 c=i==5?Mint:Colors[i];
    Box(x-24*s,y-24*s,48*s,48*s,c,16*s);
    auto stroke=[&](float a,float b,float u,float v,float d=4){Line(x+a*s,y+b*s,x+u*s,y+v*s,d*s,Snow);};
    if(i==0){
        for(int j=-1;j<=1;++j)stroke(j*9-4,9-j*3,j*9+4,-9-j*3,5);
    }else if(i==1){
        for(int j=0;j<8;++j){Point d=Dir(j*PI/4);stroke(8*d.x,8*d.y,15*d.x,15*d.y,3);}
        Box(x-6*s,y-6*s,12*s,12*s,Milk,6*s);
    }else if(i==2){
        for(int j=0;j<6;++j){Point d=Dir(j*PI/3+PI/2);stroke(0,0,16*d.x,16*d.y,3);
            Box(x+12*d.x*s-3*s,y+12*d.y*s-3*s,6*s,6*s,Snow,3*s);}
    }else if(i==3){
        stroke(6,-15,-6,0,6);stroke(-8,0,8,0,6);stroke(6,0,-5,15,6);
    }else if(i==4){
        stroke(-6,-13,6,-13);stroke(-4,-12,-4,0);stroke(4,-12,4,0);
        Box(x-11*s,y-4*s,22*s,17*s,Snow,8*s);Box(x-7*s,y+3*s,14*s,6*s,Teal,3*s);
    }else{
        stroke(-13,-6,0,-13);stroke(0,-13,13,-6);stroke(-13,-6,0,1);stroke(0,1,13,-6);
        stroke(-12,-6,-12,7);stroke(12,-6,12,7);stroke(0,1,0,13);
        stroke(-13,6,0,13);stroke(13,6,0,13);
    }
}
void ATowerDefenseHUD::DrawHUD()
{
    if(!Canvas||!Face||!PlayerOwner||!View||Canvas->SizeX<10||Canvas->SizeY<10)return;
    using namespace TDView;
    ScaleUI=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    DX=(Canvas->SizeX-1600*ScaleUI)*.5f;DY=(Canvas->SizeY-900*ScaleUI)*.5f;
    float ax=0,ay=0;
    bool mouse=PlayerOwner->GetMousePosition(ax,ay);
    MX=mouse?(ax-DX)/ScaleUI:-1000;MY=mouse?(ay-DY)/ScaleUI:-1000;
    auto over=[&](float x,float y,float w,float h){return MX>=x&&MX<=x+w&&MY>=y&&MY<=y+h;};
    auto key=[&](const FKey& k){return PlayerOwner->WasInputKeyJustPressed(k);};
    bool click=key(EKeys::LeftMouseButton),right=key(EKeys::RightMouseButton);
    int& Focus=Hand.Focus;
    const int& Pick=Hand.Pick;
    const bool cancelled=key(EKeys::Escape) && DropSelection();
    if(cancelled){click=false;right=false;}

    const bool volumeHover=over(1020,24,342,60);
    const bool wasDragging=Hand.Dragging;
    if(click && over(Controls::SliderLeft-14,30,Controls::SliderWidth+28,48))
        Hand.Dragging=true;
    const int previous=Hand.Volume;
    if(Hand.Dragging){
        if(mouse)Hand.slide(MX);
        Hand.Dragging=mouse && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
        click=false;
    }else if(volumeHover){
        if(key(EKeys::MouseScrollUp))Hand.setVolume(Hand.Volume+5);
        if(key(EKeys::MouseScrollDown))Hand.setVolume(Hand.Volume-5);
    }
    if(Hand.Volume==0 && previous>0 && Sound)Sound->ResetAudio();
    if(!Hand.Dragging && (wasDragging || previous!=Hand.Volume)){
        if(GConfig){
            GConfig->SetInt(TEXT("TowerDefense.Audio"),TEXT("Volume"),Hand.Volume,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        Tone(620,.12f,.12f,1.25f);
    }
    bool toggle=click&&over(1482,24,82,60);
    if(!G.ended()&&(key(EKeys::P)||toggle)){Pause=!Pause;click=false;}
    if(!G.ended()&&!Pause&&(key(EKeys::F)||(click&&over(1378,24,88,60))))Fast=!Fast;
    Hover=-1;
    if(!Pause&&!G.ended()&&!cancelled&&!Hand.Dragging&&!wasDragging){
        const FKey keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::B};
        for(int i=0;i<6;++i)if(key(keys[i])||(i==5&&key(EKeys::Six)))Choose(i);
        if(key(EKeys::SpaceBar)||(click&&over(1248,768,316,102)))Launch();
        if(MY<729&&MY>115){
            FVector origin,ray;
            if(mouse&&PlayerOwner->DeprojectScreenPositionToWorld(ax,ay,origin,ray)&&ray.Z<-.1){
                FVector impact=origin+ray*((2-origin.Z)/ray.Z);
                int col=FMath::RoundToInt((impact.Y+630)/90);
                int row=FMath::RoundToInt((274-impact.X)/90);
                if(col>=0&&col<Game::Cols&&row>=0&&row<Game::Rows)Hover=row*15+col;
                for(int i=0;i<Game::Count;++i)if(G.pads[i].kind>=0){
                    FVector2D q=Screen(G.pads[i].p,65);
                    if(FVector2D::Distance(q,FVector2D(MX,MY))<32){Hover=i;break;}
                }
            }
        }
        if(right){
            if(Hover>=0&&G.pads[Hover].block&&G.pads[Hover].kind<0){
                if(G.lift(Hover)){NoticeFor=0;Tone(440,.12f,.1f,.6f);}
                else Tell(TEXT("웨이브 사이에만 블록을 회수할 수 있어요"));
            }
            Focus=-1;
        }
        if(Focus>=0){
            if((click&&over(552,783,238,76))||key(EKeys::U)){
                const Pad& tower=G.pads[Focus];
                if(tower.level>=3)Tell(TEXT("최고 레벨입니다"));
                else if(G.gold<tower.upgrade()){
                    Tell(TEXT("골드가 부족해 타워를 강화할 수 없어요"),
                        GoldShortfall(tower.upgrade(),G.gold));
                }else if(G.boost(Focus)){
                    NoticeFor=0;
                    Tone(515,.2f,.14f,2);
                }
            }else if((click&&over(808,783,203,76))||key(EKeys::Delete)){
                G.sell(Focus);Focus=-1;NoticeFor=0;Tone(380,.18f,.12f,.7f);
            }else if(click&&over(1028,783,168,76)){Focus=-1;NoticeFor=0;}
        }else if(click){
            for(int j=0;j<6;++j)if(over(36+j*199,768,186,102))Choose(j==0?5:j-1);
        }
        if(click&&Hover>=0&&Focus>=0&&G.pads[Hover].kind<0){Focus=-1;NoticeFor=0;click=false;}
        if(click&&Hover>=0&&(Hand.holding()||G.pads[Hover].kind>=0)){
            const Pad& p=G.pads[Hover];
            NoticeFor=0;
            if(p.kind>=0){Hand.inspect(Hover);Tone(650);}
            else if(!Game::ground(Hover))Tell(TEXT("바위와 입구, 캠프에는 설치할 수 없어요"));
            else if(Hand.tower()&&G.gold<Catalog[Pick].cost){
                Tell(TEXT("골드가 부족해 타워를 설치할 수 없어요"),
                    GoldShortfall(Catalog[Pick].cost,G.gold));
            }
            else if(!p.block&&G.used>=Game::Limit){
                Tell(Pick==5?TEXT("블록을 더 설치할 수 없어요"):TEXT("새 블록에 타워를 설치할 수 없어요"),
                    FString::Printf(TEXT("블록 %d / %d 사용 중   ·   블록 한도에 도달했어요"),G.used,Game::Limit));
            }
            else if(!p.block&&G.running)Tell(TEXT("전투 중에는 기존 블록에만 타워를 세울 수 있어요"));
            else if(!p.block&&G.search(Hover).empty())Tell(TEXT("캠프까지 한 길은 남겨 주세요"));
            else if(Pick==5){
                if(p.block)Tell(TEXT("아래에서 타워를 선택하고 블록을 클릭하세요"));
                else if(G.put(Hover)){Tone(345,.13f,.11f,1.75f);Focus=-1;}
            }else if(G.build(Hover,Pick)){Tone(530,.18f,.12f,1.55f);Focus=-1;}
            else Tell(TEXT("이 칸에는 타워를 설치할 수 없어요"));
        }
    }
    // Preview a proposed maze, leaving the active simulation unchanged.
    if(Hand.holding()&&Game::ground(Hover)&&G.pads[Hover].kind<0&&Focus<0){
        const auto& p=G.pads[Hover];
        bool trial=!p.block&&!G.running&&G.used<Game::Limit;
        auto way=trial?G.search(Hover):std::vector<int>{};
        bool ok=p.block?Pick!=5:!way.empty();
        if(Hand.tower()&&G.gold<Catalog[Pick].cost)ok=false;
        uint32 tint=ok?Snow:Berry;
        if(trial&&way!=G.route)for(int j=1;j<int(way.size());++j){
            auto a=Screen(G.pads[way[j-1]].p,6),b=Screen(G.pads[way[j]].p,6);
            Line(a.X,a.Y,b.X,b.Y,6,Teal);Line(a.X,a.Y,b.X,b.Y,2,Snow);
        }
        auto q=Screen(p.p,p.block?26:3);
        Box(q.X-39,q.Y-34,78,68,tint,0,.33f);
        for(int k=0;k<4;++k){
            int u=k<2?-1:1,v=k%2?-1:1;
            Line(q.X+39*u,q.Y+34*v,q.X+22*u,q.Y+34*v,4,tint);
            Line(q.X+39*u,q.Y+34*v,q.X+39*u,q.Y+19*v,4,tint);
        }
    }
    int sel=Focus>=0?Focus:Hand.holding()?Hover:-1;
    if(Game::ground(sel)){
        const Pad& p=G.pads[sel];
        float radius=p.kind>=0?p.radius():Hand.tower()?Catalog[Pick].range:0;
        if(radius>0){
            for(int i=0;i<80;i+=2){
                auto a=Screen(p.p+Dir(i*PI/40)*radius,5),b=Screen(p.p+Dir((i+1)*PI/40)*radius,5);
                Line(a.X,a.Y,b.X,b.Y,3,Snow);
            }
        }
    }
    DrawAttacks();
    for(const auto& m:G.mobs){
        if(m.hp>=m.cap&&m.type!=3)continue;
        auto q=Screen(m.p,m.type==3?116:68);
        float w=m.type==3?78:34;
        Box(q.X-w*.5-2,q.Y-2,w+4,9,Navy,5);
        Box(q.X-w*.5,q.Y,w*FMath::Clamp(m.hp/m.cap,.01f,1.f),5,m.ice>0?Blue:m.venom>0?Green:Pink,3);
    }
    auto pill=[&](float x,float w,uint32 color=Paper){
        Box(x,29,w,60,Deep,23);Box(x,24,w,60,color,23);
    };
    pill(36,129);Box(55,41,17,18,Pink,9);Box(68,41,17,18,Pink,9);
    Line(59,51,70,65,11,Pink);Line(81,51,70,65,11,Pink);
    Label(122,54,FString::FromInt(G.lives),29,Navy);
    pill(183,153);Box(202,39,30,30,0xEF9326,16);Box(204,39,26,25,Yellow,14);
    Label(217,51,TEXT("G"),18,0xAB6411);Label(279,54,FString::FromInt(G.gold),27,Navy);
    pill(354,226);
    Icon(5,390,54,.78f);
    Label(487,54,FString::Printf(TEXT("사용 %d / %d"),G.used,Game::Limit),23,Navy);
    pill(598,404);
    const int wv=G.running||G.ended()?G.wave:FMath::Min(G.wave+1,10);
    Label(698,53,FString::Printf(TEXT("WAVE  %02d / 10"),wv),24,Navy);
    for(int j=0;j<10;++j)Box(792+j*18,46,13,16,j<G.wave?j==G.wave-1&&G.running?Pink:Teal:0xDFE8F2,5);

    // The speaker and live percentage stay visible without a pop-up.
    pill(1020,342);
    Box(1039,47,12,14,Navy,3);
    for(int k=0;k<=10;++k)Line(1047+k,48-k*.76f,1047+k,60+k*.76f,2,Navy);
    if(Hand.Volume==0){
        Line(1064,49,1074,59,3,Navy);Line(1064,59,1074,49,3,Navy);
    }else{
        for(int ring=0;ring<(Hand.Volume>45?2:1);++ring){
            float r=9+ring*7;
            for(int k=-5;k<5;++k){
                auto a=Dir(k*.16f),b=Dir((k+1)*.16f);
                Line(1057+r*a.x,54+r*a.y,1057+r*b.x,54+r*b.y,3,Navy);
            }
        }
    }
    float thumb=Hand.thumb();
    Box(Controls::SliderLeft,49,Controls::SliderWidth,10,0xD8E1EF,5);
    if(Hand.Volume>0)Box(Controls::SliderLeft,49,thumb-Controls::SliderLeft,10,Teal,5);
    Box(thumb-11,43,22,22,Navy,11);
    Box(thumb-7,47,14,14,Hand.Dragging?Yellow:Mint,7);
    Label(1320,54,FString::Printf(TEXT("%d%%"),Hand.Volume),22,Navy);
    pill(1378,88,Fast?Yellow:Paper);Label(1422,54,Fast?TEXT("2x"):TEXT("1x"),26,Navy);
    pill(1482,82);Box(1510,42,9,25,Navy,3);Box(1527,42,9,25,Navy,3);
    FString hint;
    if(NoticeFor>0&&NoticeDetail.IsEmpty())hint=Notice;
    else if(Hand.Dragging||volumeHover)hint=TEXT("효과음 크기    ·    슬라이더를 드래그하거나 마우스 휠로 조절하세요");
    else if(Focus>=0)hint=TEXT("U 강화    ·    Delete 판매    ·    ESC 선택 해제");
    else if(G.running)hint=FString::Printf(TEXT("%d마리 남음    ·    1~5 타워 선택    ·    ESC 선택 해제"),Rounds[G.wave-1].count-G.emitted+int(G.mobs.size()));
    else if(!Hand.holding())hint=TEXT("B 블록 선택    ·    1~5 타워 선택    ·    설치한 타워를 클릭하면 강화할 수 있어요");
    else if(Pick==5)hint=TEXT("잔디 클릭으로 블록 설치    ·    우클릭으로 회수    ·    ESC 선택 해제");
    else hint=FString::Printf(TEXT("%s    ·    잔디나 블록 클릭    ·    ESC 선택 해제"),Tips[Pick]);
    for(int j=0;j<6&&Focus<0;++j)if(over(36+j*199,768,186,102))hint=Tips[j==0?5:j-1];
    Box(381,729,838,31,Navy,15);Label(800,744,hint,19,Paper);
    if(Focus<0){
        for(int j=0;j<6;++j){
            int i=j==0?5:j-1;
            float x=36+j*199,y=Pick==i?759:768;
            bool hot=over(x,768,186,102);
            Box(x,y+7,186,102,Deep,24);
            Box(x,y,186,102,Pick==i?Yellow:hot?Mint:Paper,24);
            Box(x+5,y+5,176,92,Pick==i?Navy:Paper,20);
            Icon(i,x+44,y+51,1.25f);
            uint32 ink=Pick==i?Paper:Navy;
            Label(x+125,y+34,Names[i],24,ink);
            FString price=i==5?TEXT("무료"):FString::Printf(TEXT("%d G"),Catalog[i].cost);
            Label(x+125,y+67,price,21,i!=5&&G.gold<Catalog[i].cost?Berry:Pick==i?Yellow:MutedInk);
            Box(x+6,y+6,25,23,Navy,8);Label(x+18,y+17,i==5?TEXT("B"):FString::FromInt(i+1),16,Paper);
        }
    }else{
        const auto& p=G.pads[Focus];
        Box(36,768,1181,103,Navy,24);Icon(p.kind,89,819,1.3f);
        Label(145,801,FString::Printf(TEXT("%s   Lv.%d"),Names[p.kind],p.level),25,Paper,false);
        Label(145,838,Tips[p.kind],20,Milk,false);
        Box(552,783,238,76,Yellow,20);
        Label(671,821,p.level<3?FString::Printf(TEXT("강화   %d G"),p.upgrade()):TEXT("최고 레벨"),24,Navy);
        Box(808,783,203,76,Paper,20);Label(910,821,FString::Printf(TEXT("판매   %d G"),p.paid*7/10),22,Navy);
        Box(1028,783,168,76,Mint,20);Label(1112,821,TEXT("닫기"),23,Navy);
    }
    Box(1248,775,316,102,Deep,25);Box(1248,768,316,102,G.running?Navy:Pink,25);
    Label(1406,806,G.running?TEXT("방어 중"):wv%5==0?TEXT("보스 웨이브 시작"):TEXT("웨이브 시작"),30,Paper);
    Label(1406,844,G.running?FString::Printf(TEXT("%d / %d"),G.emitted,Rounds[G.wave-1].count):TEXT("SPACE"),19,Milk);
    if(!Pause&&!G.ended())DrawAnnouncements();
    if(Pause||G.ended()){
        Box(-DX/ScaleUI,-DY/ScaleUI,Canvas->SizeX/ScaleUI,Canvas->SizeY/ScaleUI,Deep,0,.6f);
        Box(502,295,596,320,Navy,34);Box(502,286,596,320,Paper,34);
        Label(800,359,Pause?TEXT("잠시 쉬어 가요"):G.won?TEXT("캠프 방어 성공!"):TEXT("캠프가 점령됐어요"),44,Navy);
        Label(800,427,FString::Printf(TEXT("웨이브 %d   ·   처치 %d   ·   남은 체력 %d"),G.wave,G.kills,G.lives),23,MutedInk);
        Box(628,480,344,81,Pause?Mint:Yellow,23);
        Label(800,520,Pause?TEXT("계속하기   P"):TEXT("다시 도전   R"),26,Navy);
        if(click&&over(628,480,344,81)){if(Pause)Pause=false;else ResetRun();}
        else if(G.ended()&&key(EKeys::R))ResetRun();
    }
}
