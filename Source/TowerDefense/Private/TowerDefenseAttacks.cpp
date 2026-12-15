#include "TowerDefenseHUD.h"
#include "TowerDefensePalette.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace TDCombat
{
using V=FVector2D;
static V Unit(float angle){return V(FMath::Cos(angle),FMath::Sin(angle));}
static V Normal(V v){return V(-v.Y,v.X);}
static float Sat(float t){return FMath::Clamp(t,0.f,1.f);}
static float Out(float t){return 1.f-FMath::Square(1.f-Sat(t));}
static const FLinearColor WhiteHot(1,1,1),Gold(1,.64f,.06f),Violet(.32f,.055f,1),
    Aqua(.06f,.87f,1),Rose(1,.045f,.23f),Lime(.52f,1,.035f),Jade(.01f,.56f,.21f);

// One translucent pass, behind health bars. All geometry uses the same
// projected board space as the placement preview, including in wide viewports.
struct Accents
{
    V offset;
    float scale;
    TArray<FCanvasUVTri> triangles;

    void Tri(V a,V b,V c,FLinearColor color,float aa,float ab,float ac){
        FCanvasUVTri& t=triangles.AddDefaulted_GetRef();
        t.V0_Pos=offset+a*scale;t.V1_Pos=offset+b*scale;t.V2_Pos=offset+c*scale;
        t.V0_UV=t.V1_UV=t.V2_UV=V(.5,.5);
        t.V0_Color=t.V1_Color=t.V2_Color=color;
        t.V0_Color.A=aa;t.V1_Color.A=ab;t.V2_Color.A=ac;
    }
    void Stroke(V a,V b,float w,float end,FLinearColor color,float opacity){
        const V n=Normal((b-a).GetSafeNormal())*.5;
        Tri(a+n*w,a-n*w,b+n*end,color,opacity,opacity,opacity);
        if(end>0)Tri(b+n*end,a-n*w,b-n*end,color,opacity,opacity,opacity);
    }
    void Glow(V p,float radius,FLinearColor color,float opacity){
        V last(radius,0);
        for(int i=1;i<=14;i++){
            const V next=Unit(i*2*PI/14)*radius;
            Tri(p,p+last,p+next,color,opacity,0,0);last=next;
        }
    }
    void Ring(V p,V radius,float width,FLinearColor color,float opacity,int segments=28){
        V prev=p+V(radius.X,0);
        for(int i=1;i<=segments;i++){
            const V next=p+Unit(i*2*PI/segments)*radius;
            Stroke(prev,next,width,width,color,opacity);prev=next;
        }
    }
    void Spark(V p,float r,FLinearColor color,float opacity,float angle=0){
        for(int i=0;i<4;i++){
            V d=Unit(angle+i*PI*.5f);
            Stroke(p,p+d*(i%2?r:r*.74f),r*.42f,0,color,opacity);
        }
    }
    void Burst(V p,float u,int count,float radius,float angle,FLinearColor color){
        for(int i=0;i<count;i++){
            const V d=Unit(angle+2*PI*i/count);
            const float r=radius*(i%2?.72f:1.f)*Out(u);
            Stroke(p+d*(r*.59f),p+d*r,6*(1-u),0,i%2?WhiteHot:color,1-u);
        }
    }
    void Bolt(V a,V b,const TDGame::Effect& e){
        const bool primary=e.kind==3;
        const V dir=(b-a).GetSafeNormal(),side=Normal(dir);
        const float len=float((b-a).Size());
        const float t=e.age, fade=1-FMath::SmoothStep(.12f,e.life,t);
        const float pulse=.68f+.32f*FMath::Cos(49*t);
        const float width=(primary?1.f:.77f)*(.55f+.45f*pulse)*fade;
        // A fixed seed per strike keeps the fork positions stable on pause.
        FRandomStream random(e.id*317+(primary?int(e.a.x)*7:e.fromId*23));
        const int n=FMath::Clamp(FMath::RoundToInt(len/19.f),5,12);
        V path[13];path[0]=a;
        const float bend=FMath::Min(18.f,len*.14f);
        const float progress=Sat(t/TDGame::Effect::JumpTime);
        for(int i=1;i<=n;i++){
            const float u=i/float(n);
            const float drift=FMath::Sin(t*33+i*2.3f+e.id)*.32f;
            const float zig=(i%2?1.f:-1.f)*random.FRandRange(.32f,.85f)+drift;
            path[i]=i==n?b:a+(b-a)*u+side*(zig*bend*FMath::Sin(PI*u));
        }
        for(int i=2;i<n-1 && i<=n*progress;i+=3){
            const V d=side*((i%2?1.f:-1.f)*bend);
            V mid=path[i]+d*1.2f+dir*6;
            V tip=mid+d*.62f+dir*15;
            Stroke(path[i],mid,6*width,3*width,Violet,.82f*fade);
            Stroke(path[i],mid,2.6f*width,2*width,WhiteHot,fade);
            Stroke(mid,tip,3*width,0,Aqua,fade);
        }
        // Draw outer light first, then the saturated rim and a white filament.
        const float sizes[]={29,14,8,4};
        const FLinearColor colors[]={Violet,Violet,Aqua,WhiteHot};
        const float opacity[]={.28f,.96f,1,1};
        for(int layer=0;layer<4;layer++){
            for(int i=0;i<n && i<n*progress;i++){
                const V v=path[i],end=v+(path[i+1]-v)*Sat(progress*n-i);
                const float w=sizes[layer]*width*(1.f-.23f*i/n);
                const V cap=(end-v).GetSafeNormal()*(w*.19f);
                Stroke(v-cap,end+cap,w,w,colors[layer],fade*opacity[layer]);
            }
        }
        if(primary){
            Glow(a,44*width,Violet,fade);
            Spark(a,27*width,WhiteHot,fade,.3f+t*3);
        }
        if(progress>=1){
            const float u=(t-TDGame::Effect::JumpTime)/(e.life-TDGame::Effect::JumpTime);
            Glow(b,38*fade,Violet,.8f*fade);
            Spark(b,23*width,WhiteHot,fade,e.id+.3f);
            Burst(b,u,primary?8:5,primary?48:35,e.id,Gold);
            Ring(b,V(1,.84)*(8+31*Out(u)),3*fade,Aqua,.85f*fade,18);
        }
    }
};
}

void ATowerDefenseHUD::DrawAttacks()
{
    using namespace TDCombat;
    if(G.ended()||!White||!White->GetResource())return;
    Accents art{V(DX,DY),ScaleUI,{}};
    for(const auto& p:G.pads){
        if(p.kind!=3 || !G.running || p.wait<=0 || p.wait>.24f)continue;
        const V orb=Screen(p.p,108+3*p.level);
        const float u=1-p.wait/.24f;
        art.Glow(orb,13+22*u,Violet,.7f*u);
        for(int i=0;i<3;i++){
            const V d=Unit(G.clock*13+i*2*PI/3);
            art.Spark(orb+d*(33-23*u),4+6*u,Aqua,u);
        }
    }
    for(const auto& e:G.fx){
        if(e.age<0||e.kind==5)continue;
        const V a=Screen(e.a,e.startZ),b=Screen(e.b,e.endZ);
        const float t=e.age/e.life;
        if(e.kind==3||e.kind==7){art.Bolt(a,b,e);continue;}
        const bool frost=e.kind==2,berry=e.kind==1,poison=e.kind==4;
        const FLinearColor color=frost?Aqua:berry?Rose:poison?Lime:Gold;
        const float flash=1-Sat(e.age/.14f);
        if(flash>0){
            art.Glow(a,35*flash,color,.9f*flash);
            art.Spark(a,21*flash,WhiteHot,flash,.5f);
        }
        if(!frost && e.age<e.flight()){
            const float u=e.age/e.flight();
            auto sample=[&](float v){return Screen(e.projectile(v),e.height(v));};
            const V head=sample(u);
            V last=head;
            for(int i=1;i<=7;i++){
                const float tail=1-i/7.f;
                const V next=sample(Sat(u-i*.085f));
                art.Stroke(last,next,17*tail+3,14*tail,poison?Jade:color,.7f*tail);
                art.Stroke(last,next,6*tail+1,4*tail,berry?Gold:WhiteHot,.95f*tail);
                last=next;
            }
            art.Glow(head,berry?26:19,color,.64f);
            if(poison)art.Ring(head,V(10,10),2,Lime,.9f,12);
            continue;
        }
        const float u=frost?t:Sat((e.age-e.flight())/(e.life-e.flight()));
        const float fade=1-u;
        if(frost||berry){
            const TDGame::Point center=frost?e.a:e.b;
            const V ground=Screen(center,5);
            // Project the actual radius along both board axes for the tilted camera.
            const float r=e.radius*Sat(u*(frost?1.8f:2.3f));
            const V radius(Screen(center+TDGame::Point{r,0},5).X-ground.X,
                Screen(center+TDGame::Point{0,r},5).Y-ground.Y);
            art.Ring(ground,radius,18*fade,color,.38f*fade,44);
            art.Ring(ground,radius,6*fade,color,fade,44);
            art.Ring(ground,radius*.94,3*fade,WhiteHot,.92f*fade,44);
            if(frost){
                for(int i=0;i<12;i++){
                    const float angle=i*PI/6;
                    const V q=ground+Unit(angle)*radius;
                    art.Spark(q,8+8*fade,WhiteHot,fade,angle);
                    if(i%2==0)art.Stroke(ground+Unit(angle)*radius*.6,q,2,4,Aqua,.72f*fade);
                }
            }else{
                art.Glow(b,63*fade,Rose,.87f*fade);
                art.Spark(b,42*fade,WhiteHot,fade,.2f);
                art.Burst(b,u,10,79,e.id,Gold);
            }
        }else if(poison){
            art.Glow(b,38*fade,Jade,.8f*fade);
            for(int i=0;i<6;i++){
                const V q=b+Unit(i*PI/3+e.id)*(32*Out(u))-V(0,37*u*u);
                const float r=(i%2?6:10)*(1-u*.58f);
                art.Glow(q,r*1.6f,Jade,fade);
                art.Ring(q,V(r,r),2.5f,Lime,fade,10);
                art.Spark(q-V(r*.3,r*.3),4,WhiteHot,fade);
            }
        }else{
            art.Glow(b,24*fade,Gold,.86f*fade);
            art.Spark(b,21*fade,WhiteHot,fade,e.id);
            art.Burst(b,u,6,37,e.id,Gold);
        }
    }
    // Keep status effects legible after the initial hit, even when both are active.
    for(const auto& m:G.mobs){
        if(m.ice>0){
            const V feet=Screen(m.p,6);
            art.Ring(feet,V(23,17)*(m.type==3?1.6:1.),2.6f,Aqua,Sat(m.ice*4)*.9f,14);
        }
        if(m.venom>0){
            const V top=Screen(m.p,m.hitHeight()*1.45f);
            for(int j=0;j<2;j++){
                const float u=FMath::Fmod(G.clock*1.7f+m.id*.37f+j*.5f,1.f);
                const V q=top+V(j?11:-12,-26*u);
                art.Glow(q,10,Jade,(1-u)*.85f);
                art.Ring(q,V(1,1)*(3+4*u),2,Lime,(1-u)*Sat(m.venom*4),9);
            }
        }
    }
    if(!art.triangles.IsEmpty()){
        FCanvasTriangleItem item(art.triangles,White->GetResource());
        item.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(item);
    }
}
