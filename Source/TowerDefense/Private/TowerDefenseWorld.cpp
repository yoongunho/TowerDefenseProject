#include "TowerDefenseHUD.h"
#include "TowerDefensePalette.h"

using namespace TDArt;

void ATowerDefenseHUD::Island()
{
    FRandomStream rng(2026);
    auto orb=[&](uint32 c,double x,double y,double z,double w,double d,double h){
        Mesh(Ball,c,World(x,y,z),Size(w,d,h));
    };
    auto fir=[&](double x,double y,float s){
        if(Model(11,World(x,y,0),s))return;
        Mesh(Drum,Bark,World(x,y,23*s),Size(16,16,48)*s);
        for(int j=0;j<3;++j){
            double r=84-j*16;
            Mesh(PeakMesh,j==0?Pine:j==1?0x1ABD8C:0x6AE59C,World(x,y,(58+j*26)*s),Size(r,r,79-j*7)*s);
        }
        orb(Milk,x,y,114*s,11*s,11*s,16*s);
    };
    // Soft, terraced cliff rim and clouds below the playfield.
    Mesh(BoxMesh,Sky,World(800,414,-905),Size(18000,14000,10));
    for(int j=0;j<48;++j){
        float x=rng.FRandRange(-550,2150),y=rng.FRandRange(-1000,1070);
        float z=-rng.FRandRange(270,760),r=rng.FRandRange(130,340);
        for(int k=-2;k<=2;++k){
            float u=r*(1-.18f*FMath::Abs(k));
            orb(j%3?0xE2F8FF:0xC4EFFF,x+k*r*.39,y+20*k,z,u,u*.82,u*.7);
        }
    }
    for(int j=0;j<14;++j){
        double x=-430+175*j,y=-435+rng.FRandRange(-100,100),h=rng.FRandRange(260,580);
        Mesh(PeakMesh,j%2?0x83B2EF:0x8F97E2,World(x,y,-360),Size(500,500,h));
        Mesh(PeakMesh,Milk,World(x,y,-360+h*.36),Size(146,146,h*.29));
    }
    Mesh(BoxMesh,Soil,World(800,410,-142),Size(1410,666,252));
    Mesh(BoxMesh,0x54BA74,World(800,410,-30),Size(1420,662,49));
    for(int side:{-1,1}){
        for(int i=0;i<=19;++i){
            double x=108+i*73,y=410+side*(321+rng.FRandRange(-5,8));
            double r=rng.FRandRange(107,153);
            Mesh(Drum,0xAC5970,World(x,y,-185),Size(r,r,220+rng.FRandRange(0,100)));
            Mesh(Drum,0xE1895C,World(x,y,-84),Size(r+3,r+3,121));
            Mesh(Drum,0xFFB364,World(x,y,-46),Size(r+6,r+6,29));
            orb(0x68CD68,x,y,-20,r+15,r+19,44);
        }
        for(int i=0;i<9;++i){
            double x=800+side*704,y=118+i*73,r=rng.FRandRange(110,157);
            Mesh(Drum,0xE1895C,World(x,y,-133),Size(r,r,220));
            orb(0x62CE75,x,y,-25,r+24,r+19,51);
        }
    }
    for(int i=0;i<Game::Count;++i){
        Point p=G.pads[i].p;int x=i%15,y=i/15;
        Mesh(BoxMesh,((x+y)&1)?0x8FD969:0x98DF6D,W(p,-6),Size(88.9,88.9,12));
        if(Game::rock(i)){
            Mesh(Drum,0x58B562,W(p,6),Size(87,87,14));
            Mesh(Ball,0xB39186,W(p+Point{13,6},17),Size(58,63,47));
            Mesh(Ball,0xF5BF87,W(p+Point{-14,11},10),Size(42,41,26));
            if(y%3!=1)fir(p.x-6,p.y-9,.66f+.1f*(y%2));
            else for(int j=-1;j<=1;++j)Mesh(Ball,j==0?Mint:Pine,W(p+Point{j*18.f,-11},30),Size(37,37,46-8*FMath::Abs(j)));
        }
        else {
            for(int j=0;j<3;++j){
                Point q=p+Point{float(rng.FRandRange(-35.f,35.f)),float(rng.FRandRange(-35.f,35.f))};
                Mesh(Ball,j?0x75C966:0xBBEF79,W(q,.15f),Size(6+j*3,4,1.5));
            }
        }
    }
    for(int i=0;i<115;++i){
        double x=rng.FRandRange(74,1520),y=i%2?rng.FRandRange(46,79):rng.FRandRange(744,767);
        if(i%9==0&&i%2){fir(x,y,rng.FRandRange(.45,.9));continue;}
        float s=rng.FRandRange(6,15);
        orb(i%4?0x3EBA6B:Mint,x,y,2,2*s,2*s,s*1.9);
        for(int j=0;j<5;++j)orb(i%3?Milk:Pink,x+5*FMath::Cos(j*1.257),y+5*FMath::Sin(j*1.257),s+2,7,7,6);
        orb(Yellow,x,y,s+4,7,7,6);
    }
    for(int side:{-1,1})for(int j=0;j<9;++j){
        int y=100+j*75;
        if(FMath::Abs(y-(side<0?230:590))<100)continue;
        fir(800+side*(713+14*(j%2)),y,.57f+.21f*(j%3));
    }
    // Trailhead arch and summit lodge.
    Point gate=G.pads[Game::Start].p;
    if(!Model(12,W(gate))){
    Mesh(Drum,Purple,W(gate,5),Size(89,89,11));
    Mesh(Drum,Pink,W(gate,12),Size(71,71,3));
    for(int s:{-1,1}){
        Point post=gate+Point{-25,s*35.f};
        Mesh(Drum,Milk,W(post,39),Size(13,13,77));
        for(int j=0;j<3;++j)Mesh(Drum,Pink,W(post,14+j*25),Size(14,14,12));
        Mesh(Ball,Yellow,W(post,79),Size(19,19,19));
    }
    Mesh(BoxMesh,Pink,W(gate+Point{-25,0},74),Size(18,77,15));
    }
    Point goal=G.pads[Game::Goal].p;
    if(Model(13,W(goal)))return;
    Mesh(Drum,Teal,W(goal,5),Size(92,92,12));
    Mesh(Drum,Milk,W(goal,38),Size(72,72,61));
    Mesh(Drum,Yellow,W(goal,17),Size(76,76,12));
    Mesh(PeakMesh,Berry,W(goal,89),Size(104,104,63));
    Mesh(Ball,Yellow,W(goal,118),Size(19,19,17));
    Mesh(Drum,Bark,W(goal,137),Size(4,4,42));
    Mesh(BoxMesh,Pink,W(goal+Point{17,0},149),Size(34,5,19));
    Mesh(Ball,Navy,W(goal+Point{0,32},23),Size(26,15,45));
    for(int s:{-1,1})Mesh(Ball,Blue,W(goal+Point{26.f*s,22},46),Size(14,13,17));
}

void ATowerDefenseHUD::Tower(const Pad& p)
{
    Point b=p.p;
    float pop=p.bounce>0?FMath::Sin(p.bounce*16)*p.bounce*17:0;
    if(!Model(10,W(b,pop))){
    Mesh(BoxMesh,Teal,W(b,7),Size(78,78,14));
    Mesh(BoxMesh,0x49E0C4,W(b,17+pop),Size(77,77,14));
    Mesh(BoxMesh,0x8AFFDA,W(b,24+pop),Size(62,62,3));
    for(int i:{-1,1})for(int j:{-1,1})
        Mesh(Drum,Milk,W(b+Point{29.f*i,29.f*j},25+pop),Size(7,7,4));
    }
    if(p.kind<0){
        Mesh(BoxMesh,Teal,W(b,26+pop),Size(9,32,2));
        Mesh(BoxMesh,Teal,W(b,26+pop),Size(32,9,2));return;
    }
    int t=p.kind;uint32 hue=Colors[t];
    float z=62+pop+3*p.level+2*FMath::Sin(G.clock*3+b.x)-p.kick*29;
    if(Shapes[4+t]&&Shapes[9]){
        Model(9,W(b,26+pop));
        const float recoil=p.kick/.18f;
        const float pulse=FMath::Sin(PI*recoil);
        const Point shift=Dir(p.angle)*((t==2?0.f:t==3?-3.f:-8.f)*pulse);
        Model(4+t,W(b+shift,z+5*pulse),1+.035f*(p.level-1)+.085f*pulse,-FMath::Cos(p.angle)*19);
        for(int j=0;j<p.level;++j)Mesh(Ball,Yellow,W(b+Point{(j-(p.level-1)*.5f)*12,30},39+pop),Size(9,8,9));
        return;
    }
    Mesh(Drum,Navy,W(b,31+pop),Size(64,64,10));
    Mesh(Drum,Milk,W(b,41+pop),Size(56,56,17));
    Mesh(Drum,hue,W(b,47+pop),Size(61,61,8));
    for(int j=0;j<p.level;++j)Mesh(Ball,Yellow,W(b+Point{(j-(p.level-1)*.5f)*12,28},39+pop),Size(9,8,9));
    Point aim=Dir(p.angle),cross=Dir(p.angle+PI*.5f);
    Mesh(Ball,hue,W(b,z),Size(61,61,54));
    Mesh(Ball,Navy,W(b+Point{0,18},z+8),Size(41,22,26));
    for(int i:{-1,1})Mesh(Ball,Snow,W(b+Point{i*8.f,28},z+13),Size(5,5,10));
    if(t==0||t==1){
        Point tip=b+aim*(42-p.kick*38);
        Link(Teal,W(b,z+11),W(tip,z+24),t?26:17);
        Link(Milk,W(tip-aim*10,z+21),W(tip,z+24),t?31:22);
        Link(Navy,W(tip,z+24),W(tip+aim*2,z+25),t?20:13);
        for(int i:{-1,1})Mesh(Ball,t?Mint:Milk,W(b+cross*(13.f*i),z+26),Size(19,14,14));
    }else if(t==2){
        for(int j=0;j<6;++j){
            Point q=b+Dir(j*PI/3+G.clock*.86f)*22;
            Link(Milk,W(b,z+18),W(q,z+34),5);
            Mesh(Ball,Blue,W(q,z+34),Size(12,12,12));
        }
        Mesh(PeakMesh,Milk,W(b,z+32),Size(23,23,35));
    }else if(t==3){
        Mesh(Drum,Yellow,W(b,z+34),Size(13,13,34));
        for(int j=0;j<3;++j)Mesh(Drum,Purple,W(b,z+23+j*9),Size(32-j*4,32-j*4,5));
        Mesh(Ball,Milk,W(b,z+54+p.kick*30),Size(23,23,23));
    }else{
        Mesh(Drum,Milk,W(b,z+23),Size(25,25,16));
        for(int j=-1;j<=1;++j)Mesh(Ball,j==0?Mint:Green,W(b+Point{j*14.f,0},z+38-6*FMath::Abs(j)),Size(19,19,23));
    }
}

void ATowerDefenseHUD::Visitor(const Critter& m)
{
    if(AnimatedModel(m))return;
    const uint32 body[]={0xFF7F99,0xFEC438,0x7F74EF,0xF34963};
    float a=m.travel*.086f+m.id*2,hop=FMath::Abs(FMath::Sin(a)),s=m.type==3?1.75f:m.type==2?1.26f:m.type==1?.82f:1;
    float z=(23+hop*9)*s;
    uint32 c=m.flash>0?Milk:m.ice>0?Blue:m.venom>0?Green:body[m.type];
    const FRotator facing=VisitorFacing(G,m);
    const FVector center=W(m.p,z);
    auto place=[&](float x,float y,float dz){
        return center+facing.RotateVector(FVector(-y,x,dz)*s);
    };
    auto blob=[&](uint32 color,float x,float y,float dz,float w,float d,float h){
        Mesh(Ball,color,place(x,y,dz),Size(w,d,h)*s,facing);
    };
    blob(c,0,0,0,45-4*hop,41,39+6*hop);
    blob(Milk,0,10,6,35,27,31);
    for(int i:{-1,1}){
        blob(Navy,7*i,20,13,4,5,8);
        blob(Pink,12*i,20,8,5,4,4);
        blob(c,21*i,0,4+i*FMath::Cos(a)*6,10,13,15);
        blob(Navy,10*i,5+i*FMath::Sin(a)*8,-16,12,17,9);
        if(m.type==1)blob(c,9*i,-4,24,11,12,24);
        if(m.type==3)Mesh(PeakMesh,Yellow,place(i*11,0,26),Size(14,14,19)*s,facing);
    }
    blob(Navy,0,22,8,4,4,3);
    if(m.type==0){blob(Pine,-5,-4,23,16,8,8);blob(Mint,6,-4,25,13,8,11);}
    if(m.type==2){blob(Purple,0,-9,15,48,26,19);blob(Yellow,0,-11,24,11,11,10);}
    if(m.type==3)Mesh(Drum,Yellow,place(0,0,21),Size(32,32,11)*s,facing);
}

void ATowerDefenseHUD::Animate()
{
    for(int i:G.route)Mesh(BoxMesh,Sand,W(G.pads[i].p,1),Size(89.95,89.95,1.8));
    for(float d=52;d<G.dist.back()-44;d+=58){
        Point p=G.at(d);
        Mesh(Ball,0xE9B474,W(p,2),Size(13,9,1.6));
        Mesh(Ball,Milk,W(p+Point{11,8},2),Size(7,5,1.6));
    }
    for(float d=FMath::Fmod(G.clock*45,165.f);d<G.dist.back();d+=165){
        Point p=G.at(d),v=(G.at(d+3)-G.at(d-3))*(1.f/6),q={-v.y,v.x};
        for(int i:{-1,1})Link(Milk,W(p-v*7+q*(i*8.f),4),W(p+v*4,4),4);
    }
    for(const auto& p:G.pads)if(p.block)Tower(p);
    ClearDeparted();
    for(const auto& m:G.mobs)Visitor(m);
    for(const auto& e:G.fx){
        float t=e.age/e.life;
        if(e.age<0)continue;
        if(e.kind==5){
            for(int j=0;j<9;++j)Mesh(BoxMesh,Colors[j%5],W(e.a+Dir(j*.698f+e.id)*(42*t),20+44*FMath::Sin(t*PI)),FVector(9-8*t),FRotator(j*11,t*540,j*27));
        }else if(e.kind==2){
            // A rising crown of ice travels out to the actual slow radius.
            const float size=FMath::Sin(PI*t);
            for(int j=0;j<12;++j){
                const float a=j*PI/6;
                Point q=e.a+Dir(a)*(e.radius*FMath::Min(1.f,1.8f*t));
                Mesh(PeakMesh,j%2?Blue:Snow,W(q,4+14*size),FVector(14,14,37)*size,FRotator(0,0,0));
            }
        }else if((e.kind==0||e.kind==1||e.kind==4)&&e.age<e.flight()){
            const float u=e.age/e.flight();
            const FVector v=W(e.projectile(u),e.height(u));
            const float d=e.kind==1?27.f:e.kind==4?19.f:14.f;
            Mesh(Ball,Colors[e.kind],v,FVector(d));
            Mesh(Ball,Milk,v+FVector(-.27*d,-.16*d,.32*d),FVector(d*.37));
            if(e.kind==1)Mesh(Ball,Mint,v+FVector(0,0,13),FVector(8,15,7),FRotator(0,360*u,0));
        }else if(e.kind==1){
            const float u=(e.age-e.flight())/(e.life-e.flight());
            for(int i=0;i<8;++i){
                Point q=e.b+Dir(i*PI/4+e.id)*(u*e.radius*.85f);
                Mesh(Ball,i%2?Berry:Pink,W(q,9+(i%2?180:265)*u*(1-u)),FVector(13*(1-u)));
            }
        }
    }
}
