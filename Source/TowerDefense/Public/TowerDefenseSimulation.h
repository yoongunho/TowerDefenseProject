#pragma once
// Independent of the renderer. Distances are in centimetres on the board.
#include <algorithm>
#include <array>
#include <vector>
#include <cmath>

namespace TDGame
{
struct Point
{
    float x=0,y=0;
    Point operator+(Point b) const {return {x+b.x,y+b.y};}
    Point operator-(Point b) const {return {x-b.x,y-b.y};}
    Point operator*(float s) const {return {x*s,y*s};}
    float len() const {return std::sqrt(x*x+y*y);}
};
struct Spec {int cost; float range, damage, delay;};
// Seed, berry, frost, lightning, nectar
inline constexpr Spec Catalog[]={
    {70,207,12,.35f}, {110,214,31,1.25f}, {85,176,6,.95f},
    {135,193,24,.83f}, {95,225,9,.62f}
};
struct Pad {
    Point p;
    bool block=false;
    int kind=-1,level=1,paid=0;
    float wait=0,angle=1.57f,kick=0,bounce=0;
    float radius() const {return Catalog[kind].range+(level-1)*17;}
    float splashRadius() const {return 88.f+6.f*level;}
    int upgrade() const {return Catalog[kind].cost*(level+1)/2;}
    float power() const {return level==1?1.f:level==2?1.85f:3.2f;}
};
struct Critter {
    int type=0,id=0;
    float hp=0,cap=0,travel=0,speed=0,ice=0,venom=0,dps=0,flash=0;
    Point p;
    float hitHeight() const {return type==3?53.f:type==2?39.f:type==1?26.f:32.f;}
    int lane() const {return type==3?0:type==2?-1:type==1?1:(id%2?1:-1);}
};
struct Effect {
    int kind;
    Point a,b;
    float age,life; // Negative age queues a visual jump, never damage.
    int id;
    float radius=0, startZ=0, endZ=0;
    int fromId=0;
    static constexpr float JumpTime=.055f;
    float flight() const {return kind==0?.105f:kind==1?.165f:.145f;}
    Point projectile(float u) const {return a+(b-a)*u;}
    float height(float u) const {
        const float arc=kind==1?86.f:kind==4?48.f:16.f;
        return startZ+(endZ-startZ)*u+4.f*arc*u*(1.f-u);
    }
};
struct Round {int count;float interval,hp;};
inline constexpr Round Rounds[]={
    {10,1.00f,46},{14,.84f,64},{17,.79f,86},{20,.7f,105},{20,.67f,131},
    {24,.58f,168},{27,.55f,207},{30,.5f,249},{33,.45f,300},{36,.43f,360}
};
struct Game
{
    std::vector<Pad> pads;
    std::vector<Point> path;
    std::vector<float> dist;
    std::vector<Critter> mobs;
    std::vector<Effect> fx;
    int gold=250,lives=15,wave=0,emitted=0,serial=0,kills=0;
    float clock=0,timer=0;
    bool running=false,won=false;
    bool ended() const {return won||lives<=0;}
    void add(Point p) {
        dist.push_back(path.empty()?0:dist.back()+(p-path.back()).len());
        path.push_back(p);
    }
    static constexpr int Cols=15,Rows=7,Count=Cols*Rows,Start=15,Goal=89,Limit=14;
    int used=0;
    std::vector<int> route;
    static bool rock(int i) {
        return (i%Cols==4 && i/Cols<4)||(i%Cols==10 && i/Cols>=3);
    }
    static bool ground(int i) {return i>=0&&i<Count&&i!=Start&&i!=Goal&&!rock(i);}
    // BFS is deterministic. A trial block never mutates the live board.
    std::vector<int> search(int extra=-1) const {
        std::array<int,Count> prev,queue;
        prev.fill(-1);prev[Start]=Start;queue[0]=Start;
        int head=0,tail=1;
        while(head<tail) {
            int i=queue[head++];
            if(i==Goal)break;
            for(int n:{i+1,i+Cols,i-Cols,i-1}){
                if(n<0||n>=Count||std::abs(n%Cols-i%Cols)>1||prev[n]!=-1||rock(n)||pads[n].block||n==extra)continue;
                prev[n]=i;queue[tail++]=n;
            }
        }
        std::vector<int> result;
        if(prev[Goal]<0)return result;
        for(int i=Goal;;i=prev[i]){result.push_back(i);if(i==Start)break;}
        std::reverse(result.begin(),result.end());return result;
    }
    void reroute() {
        path.clear();dist.clear();route=search();
        add(pads[Start].p);
        for(int j=1;j+1<int(route.size());++j) {
            Point c=pads[route[j]].p;
            Point a=c+(pads[route[j-1]].p-c)*.31f,b=c+(pads[route[j+1]].p-c)*.31f;
            if((a+b-c*2).len()<1){add(c);continue;}
            for(int k=0;k<=8;++k){
                float t=k/8.f,u=1-t;
                add(a*(u*u)+c*(2*t*u)+b*(t*t));
            }
        }
        add(pads[Goal].p);
    }
    Game() {
        for(int i=0;i<Count;++i)pads.push_back({{170.f+90*(i%Cols),140.f+90*(i/Cols)}});
        reroute();
    }
    bool put(int i) {
        if(!ground(i)||running||ended()||used>=Limit||pads[i].block||search(i).empty())return false;
        ++used;pads[i].block=true;pads[i].bounce=.38f;reroute();return true;
    }
    bool lift(int i) {
        if(!ground(i)||running||ended()||!pads[i].block||pads[i].kind>=0)return false;
        --used;pads[i]=Pad{pads[i].p};reroute();return true;
    }
    Point at(float s) const {
        auto it=std::upper_bound(dist.begin(),dist.end(),s);
        if(it==dist.end())return path.back();
        int i=int(it-dist.begin());
        if(!i)return path.front();
        return path[i-1]+(path[i]-path[i-1])*((s-dist[i-1])/(dist[i]-dist[i-1]));
    }
    Point heading(float travel) const {
        // Smooth the lane normal across the bend so the 20 cm inner
        // offset never doubles back at the tightest part of a corner.
        return at(travel+16.f)-at(travel-16.f);
    }
    bool build(int slot,int kind) {
        if(ended()||slot<0||slot>=int(pads.size())||kind<0||kind>=5||pads[slot].kind>=0||gold<Catalog[kind].cost)return false;
        if(!pads[slot].block&&!put(slot))return false;
        Pad& p=pads[slot];p.kind=kind;p.paid=Catalog[kind].cost;gold-=p.paid;p.bounce=.38f;return true;
    }
    bool boost(int slot) {
        if(ended()||slot<0||slot>=int(pads.size()))return false;
        Pad& p=pads[slot];
        if(p.kind<0||p.level==3||gold<p.upgrade())return false;
        gold-=p.upgrade();p.paid+=p.upgrade();++p.level;p.bounce=.38f;return true;
    }
    void sell(int slot) {
        if(ended()||slot<0||slot>=int(pads.size()))return;
        Pad& p=pads[slot];if(p.kind<0)return;
        gold+=p.paid*7/10;p=Pad{p.p};p.block=true;
    }
    void start() {
        if(ended()||running)return;
        ++wave;emitted=0;timer=0;running=true;
    }
    void hatch() {
        int type=(wave>=2&&emitted%4==2)?1:0;
        if(wave>=3&&emitted%6==4)type=2;
        if(wave%5==0&&emitted==Rounds[wave-1].count-1)type=3;
        constexpr float speeds[]={86,145,61,47}, health[]={1,.67f,2.3f,9.2f};
        Critter m;
        m.type=type;m.id=++serial;m.hp=m.cap=Rounds[wave-1].hp*health[type];
        m.speed=speeds[type]*(1+.023f*wave);m.p=path[0];
        mobs.push_back(m);++emitted;
    }
    void hit(Critter& m,float amount) {m.hp-=amount;m.flash=.105f;}
    void attack(Pad& p) {
        Critter* first=nullptr;
        float best=-1;
        for(auto& m:mobs)if(m.hp>0 && m.travel>best && (m.p-p.p).len()<=p.radius()){
            if(p.kind==4 && m.venom>1.55f)continue;
            first=&m;best=m.travel;
        }
        if(!first)return;
        const Spec& spec=Catalog[p.kind];
        p.angle=std::atan2(first->p.y-p.p.y,first->p.x-p.p.x);
        p.wait=spec.delay*(1-.065f*(p.level-1));p.kick=.18f;
        float power=p.power(),damage=spec.damage*power;
        Point target=first->p;
        constexpr float duration[]={.32f,.56f,.62f,.38f,.55f};
        constexpr float muzzle[]={35,35,38,46,40};
        const float area=p.kind==1?p.splashRadius():p.kind==2?p.radius():0;
        fx.push_back({p.kind,p.p,target,0,duration[p.kind],first->id,area,
            62+3*p.level+muzzle[p.kind],first->hitHeight()});
        switch(p.kind) {
        case 0:hit(*first,damage);break;
        case 1:
            for(auto& m:mobs)if((m.p-target).len()<=area)hit(m,damage);
            break;
        case 2:
            for(auto& m:mobs)if((m.p-p.p).len()<=area) {
                hit(m,damage);m.ice=1.22f+.18f*p.level;
            }break;
        case 3:{
            int visited[5]={first->id};hit(*first,damage);
            float prevZ=first->hitHeight();
            for(int j=1;j<2+p.level;++j){
                Critter* next=nullptr;float nearDist=146;
                for(auto& m:mobs) {
                    if(m.hp<=0||std::find(visited,visited+j,m.id)!=visited+j)continue;
                    float d=(m.p-target).len();if(d<nearDist){nearDist=d;next=&m;}
                }
                if(!next)break;
                visited[j]=next->id;damage*=.8f;hit(*next,damage);
                fx.push_back({7,target,next->p,-j*Effect::JumpTime,.31f,next->id,0,
                    prevZ,next->hitHeight(),visited[j-1]});
                target=next->p;prevZ=next->hitHeight();
            }break;}
        case 4:hit(*first,damage);first->venom=3.2f;first->dps=std::max(first->dps,15*power);break;
        }
    }
    void tick(float dt) {
        if(ended())return;
        clock+=dt;
        for(auto& e:fx)e.age+=dt;
        std::erase_if(fx,[](const Effect& e){return e.age>=e.life;});
        for(auto& p:pads) {p.wait-=dt;p.kick=std::max(0.f,p.kick-dt);p.bounce=std::max(0.f,p.bounce-dt);}
        if(!running)return;
        const Round& r=Rounds[wave-1];
        timer-=dt;if(emitted<r.count&&timer<=0){hatch();timer+=r.interval;}
        for(auto& m:mobs) {
            m.flash-=dt;m.ice-=dt;
            if(m.venom>0){m.hp-=m.dps*dt;m.venom-=dt;if(m.venom<=0)m.dps=0;}
            m.travel+=dt*m.speed*(m.ice>0?.53f:1.f);
            // Keep each lane readable while allowing faster visitors to pass.
            for(const auto& ahead:mobs){
                if(ahead.id==m.id)break;
                if(ahead.lane()==m.lane()&&ahead.hp>0)
                    m.travel=std::min(m.travel,std::max(0.f,ahead.travel-(ahead.type==2?48:42)));
            }
            Point v=heading(m.travel);
            float spread=std::min({20.f,m.travel*.5f,(dist.back()-m.travel)*.5f});
            m.p=at(m.travel)+Point{-v.y,v.x}*(m.lane()*std::max(0.f,spread)/std::max(.01f,v.len()));
        }
        // Track moving targets until impact. Area attacks stay at their actual centers.
        // On despawn retain the last position so the discharge doesn't snap backwards.
        for(auto& e:fx){
            if(e.kind!=3 && e.kind!=7 && e.kind!=0 && e.kind!=4)continue;
            if((e.kind==0||e.kind==4)&&e.age>e.flight())continue;
            for(const auto& m:mobs){
                if(m.id==e.id)e.b=m.p;
                if(e.fromId && m.id==e.fromId)e.a=m.p;
            }
        }
        for(auto& p:pads)if(p.kind>=0&&p.wait<=0)attack(p);
        std::erase_if(mobs,[&](const Critter& m){
            if(m.hp<=0) {
                ++kills;gold+=m.type==3?45:m.type==2?10:6;
                fx.push_back({5,m.p,m.p,0,.4f,m.id});return true;
            }
            if(m.travel>=dist.back()) {
                lives=std::max(0,lives-(m.type==3?8:m.type==2?2:1));return true;
            }
            return false;
        });
        if(lives>0&&mobs.empty()&&emitted==r.count){
            running=false;gold+=35+wave*4;won=wave==10;
        }
        // No more ticks run behind the end screen; don't freeze mid-discharge.
        if(ended())fx.clear();
    }
};
}
