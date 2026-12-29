#pragma once

namespace patrol {
// A separate test fixture exercises the observe-only path without writing.
constexpr bool enforcementValidated=true;

namespace id {
// VISE 1.0.2.1 and ViceHook. Entity arguments occupy two cells.
constexpr U Player=0x6471F11FF69D8A77, Exists=0xD1F0E9882BD42914, Dead=0x18AFB44582A4E077;
constexpr U Using=0xE5D157829F6B52FE, Seat=0x8F49AC9944BF22DD, RoadCar=0x53852E42645E00E9;
constexpr U Wheels=0xD69AB11FF2A2EE6A, Cop=0xCC532654BF7AE433, Police=0x1A222320871FDED3;
constexpr U Position=0x6C660BB25792A0F9, Forward=0xA44F6468DBED263F, Nearby=0x05DEF27D30079634;
constexpr U BoneIndex=0x3893EDB145357016, BonePosition=0xCB97E35A7D305AF1, PedBone=0xBF1794B1E83F8039;
constexpr U Ray=0x5CE1AA79C886F927, RayResult=0xAEF704E212175383;
constexpr U Wanted=0xF6740262543ACD06, Score=0xB7E09B7422A029FE, SetWanted=0x88C97E5E37D82C5F;
constexpr U Gameplay=0xB7CB1BED799F158E, FadedIn=0x0430B50DC8065BD9;
}

constexpr float range=25.f, releaseRange=32.f;
constexpr double dwell=3., roadsideDwell=.55, nearInterval=.10, scanInterval=.40, maxGap=.25;
constexpr double departureTime=8., pursuitCooldown=30.;
constexpr unsigned batchSize=16;

struct Vec {
    float x=0,y=0,z=0;
    bool finite()const{
        return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z)&&
            std::abs(x)<100000.f&&std::abs(y)<100000.f&&std::abs(z)<100000.f;
    }
    Vec operator+(Vec v)const{return {x+v.x,y+v.y,z+v.z};}
    Vec operator-(Vec v)const{return {x-v.x,y-v.y,z-v.z};}
    Vec operator*(float s)const{return {s*x,s*y,s*z};}
    float flatDot(Vec v)const{return x*v.x+y*v.y;}
    float flatSquared()const{return flatDot(*this);}
    float squared()const{return flatSquared()+z*z;}
    Ref pack()const{
        const float f[4]{x,y,z,0};
        Ref out{};
        std::memcpy(&out,f,sizeof f);
        return out;
    }
    static Vec unpack(Ref in){
        float f[4];
        std::memcpy(f,&in,sizeof f);
        return {f[0],f[1],f[2]};
    }
};

struct Pose {
    Vec at{},front{};
};

bool position(Ref handle, Vec& out){
    const auto reply=invoke(id::Position,{handle.a,handle.b,0});
    out=Vec::unpack(reply.data);
    return reply.ok&&out.finite()&&out.squared()>.0001f;
}

bool heading(Ref handle, Vec& out){
    const auto reply=get(id::Forward,handle);
    out=Vec::unpack(reply.data);
    const float flat=out.flatSquared();
    if(!reply.ok||!out.finite()||flat<.75f||out.squared()>1.05f)return false;
    out=out*(1.f/std::sqrt(flat));
    out.z=0;
    return true;
}

Ref driver(Ref vehicle){
    const auto reply=invoke(id::Seat,{vehicle.a,vehicle.b,UINT32_MAX});
    return reply.ok?reply.data:Ref{};
}

bool roadModel(U model){
    return invoke(id::RoadCar,{model}).yes()||
        (invoke(0xDEDA33888CCE42E0,{model}).yes()&&invoke(0xD7CA5AE9D45F5198,{model}).no())||
        invoke(0xEAFCEB0E8164EABF,{model}).yes();
}

bool isCurrentDriver(const Car& car){
    const auto player=invoke(id::Player);
    if(!player.ok||!(player.data==car.ped)||
       !get(id::Exists,car.ped).yes()||!get(id::Dead,car.ped).no())return false;
    const auto usingCar=invoke(id::Using,{car.ped.a,car.ped.b,0});
    return usingCar.ok&&usingCar.data==car.car&&get(id::Exists,car.car).yes()&&driver(car.car)==car.ped;
}

bool cleanWanted(Ref ped){
    const auto stars=get(id::Wanted,ped);
    const auto score=get(id::Score,ped);
    return stars.ok&&uint32_t(stars.data.a)==0&&score.ok&&uint32_t(score.data.a)==0;
}

bool gameFree(){
    return !session::stale()&&freeRoam()&&invoke(id::Gameplay).yes()&&invoke(id::FadedIn).yes();
}

constexpr uint32_t boneHash(const char* text){
    uint32_t hash=0;
    for(;*text;++text){
        hash+=uint8_t(*text);
        hash+=hash<<10;
        hash^=hash>>6;
    }
    hash+=hash<<3;
    hash^=hash>>11;
    return hash+(hash<<15);
}

struct PlatePoint {
    Vec at{};
    const char* anchor=nullptr;
};

PlatePoint platePoint(Ref car,const Pose& pose){
    // Look for a rear-center plate fixture. A missing or implausible
    // marker leaves this model unavailable for the trial.
    for(const char* name:{"numberplate","plate_r","platelight","number_plate","license_plate"}){
        const auto index=invoke(id::BoneIndex,{car.a,car.b,boneHash(name)});
        if(!index.ok||uint32_t(index.data.a)>4095)continue;
        const auto point=invoke(id::BonePosition,{car.a,car.b,uint32_t(index.data.a)});
        const Vec at=Vec::unpack(point.data),offset=at-pose.at;
        const float back=-offset.flatDot(pose.front);
        const float side=offset.x*pose.front.y-offset.y*pose.front.x;
        if(point.ok&&at.finite()&&at.squared()>.0001f&&back>=.8f&&back<=5.f&&
           std::abs(side)<=.6f&&std::abs(offset.z)<=1.2f)return {at,name};
    }
    return {};
}

bool clearRay(Ref patrol,Ref car,Vec eye,Vec point,Vec front){
    const auto from=eye.pack();
    const auto to=(point+front*.35f).pack();
    // Include traffic, people and map geometry. The patrol's own body
    // is ignored. Require the first collision to be the target's rear.
    const auto token=invoke(id::Ray,{from.a,from.b,to.a,to.b,UINT32_MAX,patrol.a,patrol.b,4});
    if(!token.ok||!uint32_t(token.data.a)||uint32_t(token.data.a)>INT32_MAX)return false;
    alignas(16) Ref hit{0xfe,0},end{},normal{},entity{};
    const auto result=invoke(id::RayResult,{uint32_t(token.data.a),
        U(&hit),U(&end),U(&normal),U(&entity),0});
    if(!result.ok||uint32_t(result.data.a)!=2||uint32_t(hit.a)!=1||!(entity==car))return false;
    const Vec impact=Vec::unpack(end);
    return impact.finite()&&impact.squared()>.0001f&&(impact-point).squared()<=.5f*.5f;
}

// No inference from low speed alone. An occupied cruiser must report
// parked, be at a roadside position, and stay free of signal/queue flags.
bool roadside(Ref police,Vec at){
    if(!get(0x37092468DD860B52,police).yes()||!get(0xA6F8F9EADD35F464,police).no()||
       !get(0x684CDB00D4E6FA8F,police).no())return false;
    const auto speed=get(0x5ACC207E04945AEF,police),heading=get(0x91D0AAF83DCF226A,police);
    float rate=0,direction=0;
    std::memcpy(&rate,&speed.data,4);std::memcpy(&direction,&heading.data,4);
    if(!speed.ok||!heading.ok||!(rate>=0&&rate<.2f)||!std::isfinite(direction))return false;
    const Ref p=at.pack();
    alignas(16) Ref edge{};
    alignas(16) float angle[4]={direction};
    if(!invoke(0xDDEDEFC91E014B73,{p.a,p.b,uint32_t(heading.data.a),U(&edge),U(angle)}).yes())return false;
    const auto side=Vec::unpack(edge);
    return side.finite()&&side.squared()>0&&(at-side).flatSquared()<=9.f&&std::abs(at.z-side.z)<1.75f;
}

struct Sample {
    enum Result {Clear,Invalid,Outside,Level,Angle,Officer,Plate,Blocked,Count};
    Result result=Invalid;
    Ref officer{};
    float distance=0;
    const char* anchor=nullptr;
    bool parked=false;
};

Sample view(const Car& car,Ref patrol,const Pose& subject,Vec at,PlatePoint& plate,bool& plateChecked){
    const Vec toCar=subject.at-at;
    if(toCar.squared()>range*range)return {Sample::Outside};
    if(std::abs(toCar.z)>1.75f)return {Sample::Level};
    if(toCar.flatSquared()<1.f)return {Sample::Angle};
    const Vec direction=toCar*(1.f/std::sqrt(toCar.flatSquared()));
    if(subject.front.flatDot(direction)<.82f)return {Sample::Angle};
    Vec front;
    if(!heading(patrol,front))return {};
    if(front.flatDot(direction)<.65f||front.flatDot(subject.front)<.4f)return {Sample::Angle};
    if(!get(id::Wheels,patrol).yes())return {Sample::Level};
    const Ref officer=driver(patrol);
    if(!officer.valid()||officer==car.ped||!get(id::Exists,officer).yes()||
       !get(id::Cop,officer).yes()||!get(id::Dead,officer).no())return {Sample::Officer};
    const auto seated=invoke(id::Using,{officer.a,officer.b,0});
    if(!seated.ok||!(seated.data==patrol))return {Sample::Officer};
    // An occupied driver's seat is required on every sample, including
    // the last one. Emergency responses and occupied officers are excluded.
    for(U action:{0x2AD242DA563387A9ULL,0x32F80E5ECB9E97D7ULL,0xC7E07B7D44331FF4ULL,
                  0x2BFDD4D201674F42ULL,0x7030AF245D52AA90ULL})
        if(!get(action,officer).no())return {Sample::Officer};
    if(!get(0x2BD8340A7E0612F6ULL,patrol).no()||!get(0xC32047AEEAF9E21BULL,patrol).no()||
       !invoke(0x9959D871B7A60E03ULL,{officer.a,officer.b,car.ped.a,car.ped.b}).no())
        return {Sample::Officer};
    if(!plateChecked){
        plateChecked=true;
        plate=platePoint(car.car,subject);
    }
    if(!plate.anchor)return {Sample::Plate};
    const auto head=invoke(id::PedBone,{officer.a,officer.b,21030,0,0}); // 1.0.2.1 SKEL_Head, zero Vec3 offset.
    const Vec eye=Vec::unpack(head.data)+front*.18f;
    if(!head.ok||!eye.finite()||eye.squared()<.0001f||
       (eye-at).squared()>3.f*3.f||eye.z-at.z<.25f||eye.z-at.z>2.5f)return {};
    const Vec ray=plate.at-eye;
    if(ray.squared()>range*range)return {Sample::Outside};
    const float length=std::sqrt(ray.flatSquared());
    if(length<1.f||subject.front.flatDot(ray)<.82f*length||front.flatDot(ray)<.65f*length)
        return {Sample::Angle};
    if(!clearRay(patrol,car.car,eye,plate.at,subject.front))return {Sample::Blocked};
    return {Sample::Clear,officer,std::sqrt(ray.squared()),plate.anchor,roadside(patrol,at)};
}

struct Encounter {
    Ref patrol{},officer{};
    double first=-1,last=-1,departed=-1,lost=-1;
    bool rolled=false,parked=false;

    void interrupt(){first=last=departed=lost=-1;}
    bool clear(Ref observer,double now,bool shoulder=false){
        departed=lost=-1;
        if(rolled)return false;
        if(!(observer==officer)||last<0||now-last>maxGap){first=now;parked=shoulder;}
        parked=parked&&shoulder;
        officer=observer;
        last=now;
        return now-first>=(parked?roadsideDwell:dwell);
    }
    void lostSight(double now,bool away){
        first=last=-1;
        if(away){
            if(departed<0)departed=now;
            if(now-departed>=departureTime)*this={};
        }else departed=-1;
        if(!rolled){
            if(lost<0)lost=now;
            if(now-lost>=1.)*this={};
        }
    }
};

struct Detector {
    Ref subject{},player{},pending{};
    U model=0;
    Encounter encounter{};
    unsigned cursor=0;
    double next=0,reportAt=0,confirmUntil=0,cooldown=0;
    unsigned counts[Sample::Count]{},scans=0,gateFailures=0;

    void pause(){
        encounter.interrupt();
        next=0;
    }

    void report(){
        if(elapsed<reportAt)return;
        reportAt=elapsed+5.;
        if(counts[Sample::Clear]||counts[Sample::Invalid]||counts[Sample::Outside]||
           counts[Sample::Level]||counts[Sample::Angle]||counts[Sample::Officer]||
           counts[Sample::Plate]||counts[Sample::Blocked]||gateFailures){
            char line[220];
            std::snprintf(line,sizeof line,
                "PatrolV2 model=%016llx scans=%u clear=%u invalid=%u outside=%u level=%u angle=%u officer=%u plate=%u blocked=%u gated=%u",
                static_cast<unsigned long long>(model),scans,counts[Sample::Clear],counts[Sample::Invalid],
                counts[Sample::Outside],counts[Sample::Level],counts[Sample::Angle],counts[Sample::Officer],
                counts[Sample::Plate],counts[Sample::Blocked],gateFailures);
            perf.note(line);
        }
        std::memset(counts,0,sizeof counts);
        scans=gateFailures=0;
    }
};

Detector state;

unsigned drawPercent(){
    static U seed=U(Perf::Clock::now().time_since_epoch().count())|1;
    U value;
    do {
        seed^=seed>>12;
        seed^=seed<<25;
        seed^=seed>>27;
        value=seed*0x2545F4914F6CDD1DULL;
    }while(value>UINT64_MAX-(UINT64_MAX%100));
    return unsigned((value-1)%100);
}

void request(const Car& car){
    // Reapply the inexpensive state/identity gates immediately before
    // writing. Issuing a native request does not prove the result.
    if(!api->toast||!gameFree()||!isCurrentDriver(car)||!cleanWanted(car.ped)||session::stale()){
        perf.note("PatrolV2 pursuit canceled in final check");
        return;
    }
    perf.activity|=Perf::Act;
    if(!invoke(id::SetWanted,{car.ped.a,car.ped.b,1}).ok){
        perf.note("PatrolV2 wanted request failed");
        return;
    }
    state.pending=car.ped;
    state.confirmUntil=elapsed+1.5;
    state.cooldown=elapsed+pursuitCooldown;
    perf.note("PatrolV2 one star requested");
}

void confirm(){
    if(!state.pending.valid())return;
    if(session::stale()||elapsed>state.confirmUntil){
        state.pending={};
        perf.note("PatrolV2 wanted result unconfirmed");
        return;
    }
    const auto player=invoke(id::Player);
    if(!player.ok||!(player.data==state.pending))return;
    const auto stars=get(id::Wanted,player.data);
    if(stars.ok&&uint32_t(stars.data.a)==1){
        state.pending={};
        plateNotice();
        perf.note("PatrolV2 one star observed");
    }
}

void record(const Car& car,Ref patrol,const Sample& sample,int mode,unsigned chance,bool validated){
    ++state.counts[sample.result];
    if(sample.result!=Sample::Clear){
        if(state.encounter.patrol==patrol)state.encounter.lostSight(elapsed,false);
        return;
    }
    if(!state.encounter.patrol.valid())state.encounter.patrol=patrol;
    if(!state.encounter.clear(sample.officer,elapsed,sample.parked))return;
    state.encounter.rolled=true;
    if(state.encounter.parked)chance=5*std::min(20u,chance);
    const unsigned roll=drawPercent();
    const bool hit=roll<std::min(chance,100u);
    const bool enforce=mode==2&&validated;
    char line[180];
    std::snprintf(line,sizeof line,
        "PatrolV2 qualified model=%016llx anchor=%s range_m=%.1f mode=%s chance=%u roll=%u hit=%d roadside=%d",
        static_cast<unsigned long long>(car.model),sample.anchor,double(sample.distance),
        enforce?"enforce":mode==2?"validation_locked":"observe",std::min(chance,100u),roll,int(hit),int(state.encounter.parked));
    perf.note(line);
    if(hit&&enforce)request(car);
}

unsigned nearby(Ref me,Ref (&batch)[batchSize]){
    alignas(16) U args[8]{};
    if(!invoke(id::Nearby,{me.a,me.b,U(args)}).ok)return 0;
    const U table=args[0];
    U count=0;
    static_assert(sizeof(Ref)==16);
    if(table<0x10000||table>UINTPTR_MAX-40-512*sizeof(Ref)||
       !readTitle(table+16,&count,8)||!count||count>512)return 0;
    if(state.cursor>=count)state.cursor=0;
    const unsigned n=std::min(batchSize,unsigned(count)-state.cursor);
    if(!readTitle(table+40+state.cursor*sizeof(Ref),batch,n*sizeof(Ref)))return 0;
    state.cursor+=n;
    return n;
}

void sample(const Car& car,int mode,unsigned chance,bool validated){
    auto& encounter=state.encounter;
    Vec carAt;
    if(!position(car.car,carAt)){
        encounter.interrupt();
        return;
    }
    if(encounter.patrol.valid()){
        const Ref police=encounter.patrol;
        const auto exists=get(id::Exists,police);
        Vec at;
        if(!exists.yes()||!position(police,at)){
            encounter.lostSight(elapsed,exists.no());
            return;
        }
        if((at-carAt).squared()>releaseRange*releaseRange){
            encounter.lostSight(elapsed,true);
            return;
        }
        encounter.departed=-1;
        if(encounter.rolled)return;
        Pose own{carAt,{}};
        if(!get(id::Police,police).yes()||!heading(car.car,own.front)){
            encounter.lostSight(elapsed,false);
            return;
        }
        PlatePoint plate{};
        bool plateChecked=false;
        record(car,police,view(car,police,own,at,plate,plateChecked),mode,chance,validated);
        return;
    }
    if(elapsed<state.cooldown)return;
    perf.activity|=Perf::Scan;
    ++state.scans;
    Ref batch[batchSize]{};
    const unsigned count=nearby(car.ped,batch);
    Pose own{carAt,{}};
    PlatePoint plate{};
    bool plateChecked=false, haveFront=false;
    unsigned candidates=0;
    for(unsigned i=0;i<count;++i){
        const Ref police=batch[i];
        if(!police.valid()||police==car.car||!get(id::Exists,police).yes()||
           !get(id::Police,police).yes())continue;
        Vec at;
        if(!position(police,at)||(at-carAt).squared()>range*range)continue;
        if(!haveFront){
            if(!heading(car.car,own.front))return;
            haveFront=true;
        }
        record(car,police,view(car,police,own,at,plate,plateChecked),mode,chance,validated);
        if(encounter.patrol.valid()||++candidates==2){
            // Resume after the last examined entry on the next scan.
            state.cursor-=count-i-1;
            return;
        }
    }
}

void tickImpl(const Car& car,bool street,int mode,unsigned chance,double dt,bool validated){
    if(!std::isfinite(dt)||dt<=0||dt>maxGap){
        state.pause();
        return;
    }
    confirm();
    if(!street||(mode!=1&&mode!=2)||!car.car.valid()||!car.ped.valid()||!car.model){
        state.pause();
        return;
    }
    if(!(car.car==state.subject)||!(car.ped==state.player)||car.model!=state.model){
        state.subject=car.car;
        state.player=car.ped;
        state.model=car.model;
        state.encounter={};
        state.next=0;
        state.reportAt=elapsed+5.;
        state.cursor=0;
        state.scans=state.gateFailures=0;
        std::memset(state.counts,0,sizeof state.counts);
    }
    if(elapsed<state.next)return;
    const bool watching=state.encounter.patrol.valid()&&!state.encounter.rolled;
    state.next=elapsed+(watching?nearInterval:scanInterval);
    if(!state.encounter.patrol.valid()&&elapsed<state.cooldown)return;
    perf.activity|=Perf::Observe;
    if(!gameFree()||!isCurrentDriver(car)||!cleanWanted(car.ped)||
       !roadModel(car.model)||!get(id::Wheels,car.car).yes()){
        state.encounter.interrupt();
        ++state.gateFailures;
        state.report();
        return;
    }
    const bool tracked=state.encounter.patrol.valid();
    sample(car,mode,chance,validated);
    if(!tracked&&state.encounter.patrol.valid())state.next=elapsed+nearInterval;
    state.report();
}

void tick(const Car& car,bool street,int mode,unsigned chance,double dt){
    tickImpl(car,street,mode,chance,dt,enforcementValidated);
}

void reset(){state={};}
}
