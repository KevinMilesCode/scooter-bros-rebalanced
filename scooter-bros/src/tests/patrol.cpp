#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

using U=uint64_t;
struct Ref {
    U a=0,b=0;
    bool valid()const{return (a||b)&&a!=UINT64_MAX;}
    bool operator==(Ref other)const{return a==other.a&&b==other.b;}
};
struct Answer {
    Ref data{};
    bool ok=false;
    bool yes()const{return ok&&(data.a&255);}
    bool no()const{return ok&&!(data.a&255);}
};
struct Car {Ref car{},ped{};U model=0;};
struct Perf {
    using Clock=std::chrono::steady_clock;
    enum {Scan=2,Act=8,Observe=32};
    unsigned activity=0;
    void note(const char* s);
} perf;
struct Host {void* toast=reinterpret_cast<void*>(1);} host;
const Host* api=&host;
double elapsed;
namespace session {bool stale();}
Answer invoke(U id,std::initializer_list<U> args={});
Answer get(U id,Ref ref){return invoke(id,{ref.a,ref.b});}
bool readTitle(uintptr_t address,void* dst,size_t size);
void plateNotice();
bool freeRoam();

#include "patrol.h"

using patrol::Vec;
constexpr Car playerCar{{4,400},{5,500},42};
constexpr Ref patrolCar{6,600}, officer{7,700}, blocker{8,800}, otherOfficer{9,900};
constexpr uintptr_t nearbyAddress=0x100000;
struct Fixture {
    Vec ownAt{20,100,30},ownFront{0,1,0};
    Vec policeAt{20,90,30},policeFront{0,1,0};
    bool ownsWheel=true,policeWheel=true,driver=true,law=true,cop=true,occupied=true,alive=true,exists=true;
    bool alivePlayer=true,gameplay=true,fade=true,mission=false,activity=false,stale=false;
    bool score=0,setFails=false,requestChangesWanted=true,finalGateFails=false;
    bool hasPlate=true,movedPlate=false,smallHitOutput=false,resultFails=false;
    bool nearReadFails=false, parked=false, signal=false, queued=false, shoulder=false, active=false;
    U denied=0;
    unsigned hitStatus=2,rollLog=0,set=0,log=0,rays=0,calls=0,peakCalls=0,toast=0,wanted=0,report=0;
    Ref collision=playerCar.car,currentOfficer=officer;
    float impactYOffset=0;
    double rolledAt=-1;
    std::vector<Ref> nearby{playerCar.car,patrolCar};
    std::string row{},notice{};
} f;

Answer num(U value){return {{value,0},true};}
Answer vec(Vec value){return {value.pack(),true};}
Answer ref(Ref value){return {value,true};}
bool session::stale(){return f.stale;}
bool freeRoam(){return !f.mission&&!f.activity&&!(f.finalGateFails&&f.rollLog);}
Vec plate(){return f.ownAt-f.ownFront*2.f+Vec{0,0,.4f};}
void plateNotice(){++f.toast;f.notice="street-registered plate";}
void Perf::note(const char* s){
    ++f.log;
    if(std::strstr(s,"qualified")){++f.rollLog;f.rolledAt=elapsed;f.row=s;}
    if(std::strstr(s,"scans="))++f.report;
}
bool readTitle(uintptr_t at,void* dst,size_t size){
    if(f.nearReadFails)return false;
    if(at==nearbyAddress+16){
        const U count=f.nearby.size();
        assert(size==sizeof count);
        std::memcpy(dst,&count,size);
        return true;
    }
    assert(at>=nearbyAddress+40&&size<=16*patrol::batchSize);
    const size_t offset=at-nearbyAddress-40;
    assert(offset+size<=f.nearby.size()*sizeof(Ref));
    std::memcpy(dst,reinterpret_cast<const uint8_t*>(f.nearby.data())+offset,size);
    return true;
}

Answer invoke(U id,std::initializer_list<U> args){
    using namespace patrol::id;
    const U* a=args.begin();
    const Ref who=args.size()>=2?Ref{a[0],a[1]}:Ref{};
    ++f.calls;
    if(id==f.denied)return {};
    switch(id){
    case 0x37092468DD860B52:return num(f.parked);
    case 0xA6F8F9EADD35F464:return num(f.signal);
    case 0x684CDB00D4E6FA8F:return num(f.queued);
    case 0x5ACC207E04945AEF:case 0x91D0AAF83DCF226A:return num(0);
    case 0xDDEDEFC91E014B73:
        *reinterpret_cast<Ref*>(a[3])=f.policeAt.pack();return num(f.shoulder);
    case 0x2AD242DA563387A9:case 0x32F80E5ECB9E97D7:case 0xC7E07B7D44331FF4:
    case 0x2BFDD4D201674F42:case 0x7030AF245D52AA90:case 0x2BD8340A7E0612F6:
    case 0xC32047AEEAF9E21B:case 0x9959D871B7A60E03:return num(f.active);
    case Player:return ref(playerCar.ped);
    case Gameplay:return num(f.gameplay);
    case FadedIn:return num(f.fade);
    case Exists:return num(!(who==patrolCar)||f.exists);
    case Dead:return num(who==playerCar.ped?!f.alivePlayer:!f.alive);
    case Using:
        assert(args.size()==3&&a[2]==0);
        if(who==playerCar.ped)return ref(playerCar.car);
        if(who==f.currentOfficer)return ref(f.occupied?patrolCar:Ref{});
        return {};
    case Seat:
        assert(args.size()==3&&a[2]==UINT32_MAX);
        if(who==playerCar.car)return ref(f.driver?playerCar.ped:Ref{});
        if(who==patrolCar)return ref(f.occupied?f.currentOfficer:Ref{});
        return {};
    case Wanted:return num(f.wanted);
    case Score:return num(f.score);
    case SetWanted:
        assert(args.size()==3&&who==playerCar.ped&&a[2]==1);
        ++f.set;
        if(f.setFails)return {};
        if(f.requestChangesWanted)f.wanted=1;
        return num(0);
    case RoadCar:return num(args.size()==1&&a[0]==playerCar.model);
    case Wheels:return num(who==playerCar.car?f.ownsWheel:f.policeWheel);
    case Nearby:
        assert(args.size()==3&&who==playerCar.ped);
        *reinterpret_cast<U*>(a[2])=nearbyAddress;
        return num(0);
    case Police:return num(who==patrolCar&&f.law);
    case Cop:return num(who==f.currentOfficer&&f.cop);
    case Position:
        assert(args.size()==3&&a[2]==0);
        return who==playerCar.car?vec(f.ownAt):vec(f.policeAt);
    case Forward:return who==playerCar.car?vec(f.ownFront):vec(f.policeFront);
    case BoneIndex:
        assert(args.size()==3&&who==playerCar.car);
        return num(f.hasPlate&&a[2]==patrol::boneHash("platelight")?12:UINT32_MAX);
    case BonePosition:
        assert(args.size()==3&&who==playerCar.car&&a[2]==12);
        return vec(f.movedPlate?f.ownAt:plate());
    case PedBone:
        assert(args.size()==5&&who==f.currentOfficer&&a[2]==21030&&!a[3]&&!a[4]);
        return vec(f.policeAt+Vec{0,0,1.25f});
    case Ray:{
        assert(args.size()==8&&a[4]==UINT32_MAX&&a[5]==patrolCar.a&&a[6]==patrolCar.b&&a[7]==4);
        ++f.rays;
        const Vec eye=Vec::unpack({a[0],a[1]}),target=Vec::unpack({a[2],a[3]});
        assert((eye-(f.policeAt+Vec{0,0,1.25f}+f.policeFront*.18f)).squared()<.001f);
        assert((target-plate()-f.ownFront*.35f).squared()<.001f);
        return num(123);
    }
    case RayResult:{
        assert(args.size()==6&&a[0]==123&&a[5]==0);
        if(f.resultFails)return {};
        if(f.smallHitOutput)*reinterpret_cast<uint8_t*>(a[1])=f.collision.valid()?1:0;
        else *reinterpret_cast<uint32_t*>(a[1])=f.collision.valid()?1:0;
        *reinterpret_cast<Ref*>(a[2])=(plate()+Vec{0,f.impactYOffset,0}).pack();
        *reinterpret_cast<Ref*>(a[4])=f.collision;
        return num(f.hitStatus);
    }
    }
    assert(false);
    return {};
}

void reset(){
    f={};perf={};elapsed=0;host.toast=reinterpret_cast<void*>(1);patrol::reset();
}
void step(double dt=.05,bool street=true,int mode=1,unsigned chance=100,bool validated=false){
    elapsed+=dt;
    const unsigned before=f.calls;
    if(validated)patrol::tickImpl(playerCar,street,mode,chance,dt,true);
    else patrol::tick(playerCar,street,mode,chance,dt);
    f.peakCalls=std::max(f.peakCalls,f.calls-before);
}
void run(double seconds,bool street=true,int mode=1,unsigned chance=100,bool validated=false){
    for(double ran=0;ran+.001<seconds;ran+=.05)step(.05,street,mode,chance,validated);
}
void noRoll(){assert(f.rollLog==0&&f.set==0&&f.toast==0);}

void rearAndPassing(){
    reset();
    run(2.95);
    noRoll();
    run(.35);
    assert(f.rollLog==1&&f.rolledAt>=3.0&&f.set==0&&f.toast==0);
    assert(f.row.find("platelight")!=std::string::npos&&f.row.find("mode=observe")!=std::string::npos);
    run(12.);
    assert(f.rollLog==1);

    reset();
    f.policeAt.y=103;
    run(4.);
    noRoll();
    f.ownAt.y=110;
    run(2.9);
    noRoll();
    run(.8);
    assert(f.rollLog==1);

    reset();
    for(int i=0;i<100;++i){
        f.policeAt.y+=.16f;f.ownAt.y+=.17f;
        step();
    }
    assert(f.rollLog==1);
}

void exclusions(){
    reset();
    f.policeFront={0,-1,0};run(4.);noRoll();assert(!f.rays);
    reset();
    f.policeAt={12,100,30};run(4.);noRoll();assert(!f.rays);
    reset();
    f.policeAt.z=33;run(4.);noRoll();assert(!f.rays);
    reset();
    f.policeAt.y=73;run(4.);noRoll();assert(!f.rays);
    reset();
    f.policeWheel=false;run(4.);noRoll();
    reset();
    f.ownsWheel=false;run(4.);noRoll();
    reset();
    f.occupied=false;run(4.);noRoll();assert(!f.rays);
    reset();
    f.cop=false;run(4.);noRoll();
    reset();
    f.law=false;run(4.);noRoll();assert(!f.rays);
    reset();
    f.alive=false;run(4.);noRoll();
    reset();
    f.driver=false;run(4.);noRoll();
    reset();
    f.alivePlayer=false;run(4.);noRoll();
    reset();
    f.hasPlate=false;run(4.);noRoll();assert(!f.rays);
    reset();
    f.movedPlate=true;run(4.);noRoll();assert(!f.rays);
    reset();
    f.collision=blocker;run(6.);noRoll();assert(f.rays&&f.report);
    reset();
    f.collision={};run(4.);noRoll();assert(f.rays);
    reset();
    f.impactYOffset=1.;run(4.);noRoll();
    reset();
    f.resultFails=true;run(4.);noRoll();
    reset();
    f.hitStatus=1;run(4.);noRoll();
    reset();
    f.smallHitOutput=true;run(4.);assert(f.rollLog==1);
    for(const auto denied:{patrol::id::Wanted,patrol::id::Score,patrol::id::Nearby,patrol::id::Position,
                           patrol::id::BoneIndex,patrol::id::BonePosition,patrol::id::PedBone,patrol::id::Ray}){
        reset();f.denied=denied;run(4.);noRoll();
    }
    reset();
    f.nearReadFails=true;run(4.);noRoll();
    reset();
    f.nearby.resize(513,patrolCar);run(4.);noRoll();
    reset();
    f.nearby.resize(512,{100,101});f.nearby[31]=patrolCar;
    run(5.);
    assert(f.rollLog==1&&f.peakCalls<70);
}

void continuity(){
    reset();
    run(2.);
    f.collision=blocker;run(.3);f.collision=playerCar.car;
    run(2.9);noRoll();
    run(.4);assert(f.rollLog==1);

    reset();
    run(2.);step(.4);run(2.95);noRoll();
    run(.45);assert(f.rollLog==1);

    reset();
    run(2.);step(.05,false);run(2.95);noRoll();
    run(.45);assert(f.rollLog==1);

    reset();
    run(2.);f.currentOfficer=otherOfficer;run(2.95);noRoll();
    run(.45);assert(f.rollLog==1);

    for(auto blocked:{&Fixture::mission,&Fixture::activity,&Fixture::stale,&Fixture::score}){
        reset();
        run(2.);f.*blocked=true;run(1.);f.*blocked=false;run(2.9);noRoll();
        run(.6);assert(f.rollLog==1);
    }
    reset();
    run(2.);f.wanted=1;run(1.);f.wanted=0;run(2.9);noRoll();
    run(.6);assert(f.rollLog==1);
    reset();
    run(40.,false,2,100,true);
    noRoll();assert(!f.calls);
    run(40.,true,0,100,true);
    noRoll();assert(!f.calls);
}

void rollAndCooldown(){
    reset();
    run(4.,true,1,0);
    assert(f.rollLog==1&&f.row.find("hit=0")!=std::string::npos);
    run(2.,false,2,100,true);
    run(10.,true,2,100,true);
    assert(f.rollLog==1&&f.set==0);
    f.policeAt.y=60;
    run(4.);
    f.policeAt.y=90;
    run(4.);
    assert(f.rollLog==1);
    f.policeAt.y=60;
    run(9.);
    f.policeAt.y=90;
    run(4.);
    assert(f.rollLog==2);

    reset();
    f.wanted=1;run(4.,true,2,100,true);noRoll();
    f.wanted=0;run(4.,true,2,100,true);
    assert(f.rollLog==1&&f.set==1&&f.toast==1&&f.wanted==1);
    assert(f.notice.find("street-registered plate")!=std::string::npos);
    f.wanted=0;f.policeAt.y=60;
    run(9.,true,2,100,true);
    f.policeAt.y=90;
    run(15.,true,2,100,true);
    assert(f.rollLog==1&&f.set==1);
    run(13.,true,2,100,true);
    assert(f.rollLog==2&&f.set==2&&f.toast==2);

    unsigned hits=0;
    for(unsigned i=0;i<40000;++i)hits+=patrol::drawPercent()<5;
    assert(hits>1600&&hits<2400);
}

void writerFailures(){
    reset();
    run(5.,true,2);
    assert(f.rollLog==1&&f.set==1&&f.toast==1);
    reset();
    f.setFails=true;run(8.,true,2,100,true);
    assert(f.rollLog==1&&f.set==1&&f.toast==0);
    reset();
    f.requestChangesWanted=false;run(8.,true,2,100,true);
    assert(f.rollLog==1&&f.set==1&&f.toast==0);
    reset();
    f.finalGateFails=true;run(5.,true,2,100,true);
    assert(f.rollLog==1&&f.set==0&&f.toast==0);
    reset();
    host.toast=nullptr;run(5.,true,2,100,true);
    assert(f.rollLog==1&&f.set==0&&f.toast==0);
}

int main(){
    reset();f.parked=f.shoulder=true;
    run(.45,true,1,5);noRoll();run(.55,true,1,5);
    assert(f.rollLog==1&&f.row.find("chance=25 ")!=std::string::npos);
    reset();f.parked=f.shoulder=f.signal=true;run(2.,true,1,5);noRoll();run(2.,true,1,5);
    assert(f.rollLog==1&&f.row.find("chance=5 ")!=std::string::npos);
    reset();f.parked=f.shoulder=f.queued=true;run(2.);noRoll();
    reset();f.parked=f.shoulder=f.active=true;run(5.);noRoll();
    reset();f.parked=f.shoulder=true;f.occupied=false;run(5.);noRoll();
    rearAndPassing();
    exclusions();
    continuity();
    rollAndCooldown();
    writerFailures();
    std::puts("Rear-plate patrol simulation passed.");
}
