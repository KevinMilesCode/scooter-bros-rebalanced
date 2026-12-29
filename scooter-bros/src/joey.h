#pragma once
#include "joey_arrival.h"
// Joey runs the story's contact service. A contact highlight alone must
// never arm a delivery. Observe the paired selections and leave the call,
// eligibility checks, cut and handover to the game.
namespace joey {
constexpr U ganado=0x65a46d35b8a9cfadULL,kept=0x2D38D84FA78DE555ULL;
U handle=0;
struct Spawn {Ref entity{};uint32_t key=0;U epoch=0;};
Spawn history[12]{};
unsigned head=0;
struct Contact {
    bool selected=false;
    double until=0;
    U epoch=0;
} contact;
fleet::Search scan{};
struct Request {
    Arrival arrival{};
    Ref caller{};
    static Point point(Ref v){
        if(!v.valid()||!get(0xD1F0E9882BD42914,v).yes())return {};
        auto location=invoke(0x6C660BB25792A0F9,{v.a,v.b,0});
        if(!location.ok)return {};
        float p[4]{};
        std::memcpy(p,&location.data,sizeof p);
        return {p[0],p[1],p[2]};
    }
    delivery::Order order{};
    delivery::Fittings fittings{};
    fleet::Guid guid{};
    Ref source{},returned{};
    uint32_t key=0;
    U epoch=0;
    double next=0,cut=0,verify=0,arrived=0;
    bool started=false,updated=false,limp=false,scanning=false;
    bool valid()const{return !session::stale()&&epoch==session::epoch.load();}
    scooter::Identity temp()const{auto id=order.id;id.saveKey=key;return id;}
    bool ours()const{
        if(!key||key==order.id.saveKey||key==order.id.serial||!valid())return false;
        delivery::Evidence now;
        return now.capture(temp())&&now.parts.flags==delivery::damageState&&
            order.before.current(temp())&&valid();
    }
    void clear(){
        if(key&&api->natives.on_script_thread()&&ours()){
            const U old=key;key=0;invoke(delivery::discardCopy,{old});
        }
        *this={};
    }
    bool capture(const Car& s){
        auto exists=api->natives.exists;
        stored::Index pool{};
        if(!exists||!exists(delivery::makeCopy)||!exists(delivery::discardCopy)||
           !exists(delivery::hooks[0])||!delivery::supported()||
           !readTitle(api->title_base+stored::poolRva,&pool,sizeof pool)||
           !pool.count||pool.count>pool.limit||pool.count>=49||pool.limit>1024||!valid())return false;
        auto made=get(delivery::makeCopy,s.car);
        if(!made.ok||!made.data.a||made.data.a>=UINT32_MAX||
           made.data.a==order.id.saveKey||made.data.a==order.id.serial)return false;
        key=uint32_t(made.data.a);
        if(!order.before.capture(temp())||!ours())return false;
        for(unsigned i=0;i<order.before.parts.count;i++){
            auto p=order.before.parts.parts[i];
            const auto got=invoke(0x3AF90116C7183177,{s.car.a,s.car.b,p.key});
            float raw=0;std::memcpy(&raw,&got.data.a,4);
            if(!got.ok||raw!=p.damage)return false;
        }
        return valid();
    }
    bool begin(){
        if(!handle||!session::handle||chapter::current()!=chapter::first||!freeRoam()||!valid())return false;
        fleet::Reader reader;
        auto owner=reader.current();
        if(!scanning&&!scan.startAll(owner,reader.root(owner)))return false;
        scanning=true;
        scan.advance(reader,reader.current(),16);
        if(scan.ongoing())return true;
        if(!scan.roster.ready())return false;
        const fleet::Vehicle* target=nullptr;
        for(unsigned i=0;i<scan.roster.size;++i){
            const auto& v=scan.roster.cars[i];
            if(v.site!=fleet::Site::personal||v.row.item!=0xd5f56270)continue;
            if(target)return false;
            target=&v;
        }
        if(!target)return false;
        guid=target->row.guid;
        order.owner=owner;
        auto& id=order.id;
        id={ganado,target->setup.serial(),0,target->setup.key()};
        if(!target->matches(id))return false;
        auto choose=[&](Ref v){
            if(!v.valid()||!get(0xD1F0E9882BD42914,v).yes()||
               get(0x6DEF2C9A2589560C,v).data.a!=ganado||
               !VehicleLink::inspectLink(v).matches(owner,guid.words))return false;
            source=v;return true;
        };
        for(unsigned i=0;i<12&&!source.valid();++i){
            auto& spawn=history[(head+11-i)%12];
            if(spawn.epoch==epoch&&spawn.key==id.saveKey)choose(spawn.entity);
        }
        if(!source.valid())choose(invoke(0xF4F4E615D069188D).data);
        if(!source.valid()){
            for(auto& x:recent.rows)if(x.car.link.matches(owner,guid.words)&&choose(x.car.car))break;
        }
        if(!source.valid())return false;
        id.variant=uint32_t(get(0xDE8970004F3DF5DE,source).data.a);
        Car s{};
        if(!id.variant||id.variant==UINT32_MAX||!inspect(s,&id,source)||s.owner!=owner||
           !s.link.matches(owner,guid.words)||!valid())return false;
        limp=s.tier==Damage::totaled||s.tier==Damage::disabled;
        if(!limp&&(!delivery::eligible(s)||!capture(s)))return false;
        if(!limp){
            caller=s.ped;
            arrival.begin(point(source),point(caller));
        }
        order.original=Plate::sample(source);
        fittings=delivery::Fittings::inspect(source,"joey-source");
        order.expires=elapsed+48;
        perf.note(limp?"JoeyV1 wreck recovery armed":"JoeyV1 damage copy verified");
        return true;
    }
    void poll(){
        if(!started)return;
        if(!valid()||delivery::job.active()||focus.bound()){clear();return;}
        if(!order.id.valid()){
            if(!begin()){perf.note("JoeyV1 no eligible live source");clear();}
            return;
        }
        if(arrival.tracking&&!returned.valid()&&!limp&&order.active()){
            // The underground transition may last a single frame. Only
            // watch while a verified long-distance Contacts call is active.
            if(arrival.sample(elapsed,point(source),point(caller))){
                if(!(invoke(0x6471F11FF69D8A77).data==caller)||
                   !invoke(0xAD6886E212DF34E0).no()||
                   !get(0x8CECADBE873CCEE5,source).yes())return;
                // Reuse the standard empty-seat, health, part, identity,
                // owner and copy checks below. Never repair on our own.
                cut=elapsed+2;returned=source;updated=true;
                perf.note("JoeyV2 remote handoff observed");
            }
        }
        if(elapsed<next)return;
        next=elapsed+.06;
        if(!order.active()||chapter::current()!=chapter::first||fleet::Reader{}.current()!=order.owner){
            perf.note("JoeyV1 call window closed");clear();return;
        }
        if(!updated)return;
        // For a driveable truck the game can repair the same entity during
        // its player switch. A wreck gets a new entity with the original key.
        if(invoke(0xAD6886E212DF34E0).yes()){cut=elapsed+2;return;}
        if(!returned.valid()&&!limp&&cut>elapsed)returned=source;
        if(!returned.valid()||!freeRoam())return;
        if(!verify&&returned==source&&elapsed>=cut){clear();return;}
        const Ref v=returned;
        Car after{};
        if(!inspect(after,&order.id,v)||after.owner!=order.owner||
           !after.link.matches(order.owner,guid.words))return;
        const auto seat=invoke(0x8F49AC9944BF22DD,{v.a,v.b,UINT32_MAX});
        if(!seat.ok||seat.data.valid()){clear();return;}
        if(verify){
            char msg[120];
            std::snprintf(msg,sizeof msg,"JoeyV1 returned engine=%.4f body=%.4f drivable=%d tier=%s",
                          after.engine,after.body,int(after.drivable),name(after.tier));
            perf.note(msg);clear();return;
        }
        if(!after.drivable||after.tier!=Damage::clean||after.engine<.9999f||
           after.body<.9999f||after.tank<.9999f||!valid())return;
        if(limp){
            // On this Ganado the native scales input damage by five.
            // 0.86 produces measured 0.30 health. Never replay fatal parts.
            if(order.id.variant!=0x1ae1f4f1||v==source){clear();return;}
            if(!arrived){arrived=elapsed;return;}
            if(elapsed-arrived<.9)return;
            auto result=invoke(0x74B9AB107423A466,{v.a,v.b,0x3f5c28f6});
            char msg[112];
            std::snprintf(msg,sizeof msg,"JoeyV1 initial recovery engine=%.4f",get(0xBC4DDF7E6F240053,v).fraction());
            perf.note(msg);
            perf.note(result.ok?"JoeyV1 limp recovery requested":"JoeyV1 recovery refused");
        }else{
            if(!ours()){clear();return;}
            for(unsigned i=0;i<order.before.parts.count;++i){
                auto got=invoke(0x3AF90116C7183177,{v.a,v.b,order.before.parts.parts[i].key});
                if(!got.ok||uint32_t(got.data.a)){clear();return;}
            }
            if(!valid())return;
            auto result=invoke(delivery::hooks[0],{v.a,v.b,key,2});
            perf.note(result.yes()?"JoeyV1 damage restored":"JoeyV1 restore refused");
            if(result.yes())delivery::audit={v,elapsed+1,order};
        }
        if(fittings.known()&&valid())
            delivery::plateReturn={v,order.id,order.owner,guid,fittings,order.original,elapsed+1,elapsed+6};
        verify=next=elapsed+.35;
    }
} request;
void vehicle(uintptr_t i,U hash,const U* a,uint32_t n,const U* out){
    if(!a||!out||!(out[0]&255)||n<4||!a[2])return;
    Ref v{a[0],a[1]};
    if(!v.valid())return;
    uint32_t key=uint32_t(a[2]);
    bool spawn=i==39&&hash==delivery::hooks[1]&&n==5;
    if(spawn)history[head++%12]={v,key,session::epoch.load()};
    if(!request.started||!request.valid()||key!=request.order.id.saveKey||request.verify)return;
    if(i==53&&hash==kept&&n==4&&v==request.source&&a[3]==1)request.updated=true;
    if(spawn&&request.updated&&a[4]==1&&!(v==request.source))request.returned=v;
}
void phone(const uint32_t* e){
    if(e[0]!=0xb841988c)return;
    if(e[2]==0xdfa7f6e3){contact={true,elapsed+.12,session::epoch.load()};return;}
    bool call=contact.selected&&e[1]==0&&e[2]==0x6273d2ed&&elapsed<contact.until&&
        contact.epoch==session::epoch.load()&&!session::stale();
    contact={};
    if(call&&!request.started){request.started=true;request.epoch=session::epoch.load();}
}
void reset(){contact={};request.clear();}
void tick(){request.poll();}
}
