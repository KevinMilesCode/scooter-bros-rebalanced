#pragma once
// Plate lettering and the two hardware slots are independent. Look up
// the source on this order only. No guessed factory, style or slot IDs
// are fitted, and the fit native must never toggle an occupied slot.
struct Fittings {
    static constexpr U query=0x5F92584040AFFA8B,slotOf=0xAC7E989CA0303B7A,
        fit=0xF8D9720AB9633C40,typeId=0x326D86CE4371B078,brokenId=0x0C94A506AA60A6C2;
    static constexpr uint32_t slots[]={0xe6190438,0xa239ac32};
    uint32_t item[2]{UINT32_MAX,UINT32_MAX};
    int type=-1,broken=-1;
    static uint32_t installed(Ref car,unsigned i){
        auto v=invoke(query,{car.a,car.b,slots[i]});
        return v.ok?uint32_t(v.data.a):UINT32_MAX;
    }
    static Fittings inspect(Ref car,const char* stage){
        Fittings result{};
        auto exists=api->natives.exists;
        if(!car.valid()||session::stale()||!exists||!exists(query))return result;
        for(unsigned i=0;i<2;i++)result.item[i]=installed(car,i);
        if(exists(typeId)){
            auto got=get(typeId,car);
            if(got.ok&&got.data.a<=3)result.type=int(got.data.a);
        }
        if(exists(brokenId)){
            auto got=get(brokenId,car);
            if(got.ok&&got.data.a<4096)result.broken=int(got.data.a);
        }
        char line[128];
        std::snprintf(line,sizeof line,"PlateV2 stage=%s base=%08x front_rear=%08x type=%d broken=%d",
            stage,result.item[0],result.item[1],result.type,result.broken);
        perf.note(line);return result;
    }
    bool known()const{return item[0]!=UINT32_MAX&&item[1]!=UINT32_MAX;}
    bool allows(const Fittings& now)const{
        if(!known()||!now.known()||type<0||type==3||now.type<0||(!item[0]&&!item[1]))return false;
        for(unsigned i=0;i<2;++i)if(now.item[i]&&now.item[i]!=item[i])return false;
        return true;
    }
};
struct PlateReturn {
    Ref vehicle{};
    scooter::Identity id{};
    uint32_t owner=0;
    fleet::Guid guid{};
    Fittings source{};
    Plate original{};
    double due=0,expires=0;
    unsigned tried=0,empty=0;
    bool matches()const{
        return !session::stale()&&guid.valid()&&owner&&fleet::Reader{}.current()==owner&&
            get(0xD1F0E9882BD42914,vehicle).yes()&&get(0x18AFB44582A4E077,vehicle).no()&&
            get(0x6DEF2C9A2589560C,vehicle).data.a==id.model&&
            uint32_t(get(0xDE8970004F3DF5DE,vehicle).data.a)==id.variant&&
            VehicleLink::inspectLink(vehicle).matches(owner,guid.words);
    }
    void check(){
        if(!vehicle.valid()||elapsed<due)return;
        if(elapsed>=expires||!matches()||!freeRoam()||shop::garage.open()||job.active()){
            *this={};return;
        }
        auto now=Fittings::inspect(vehicle,tried?"verify":empty?"settled":"after");
        if(!source.allows(now)||!api->natives.exists||!api->natives.exists(Fittings::slotOf)||
           !api->natives.exists(Fittings::fit)){*this={};return;}
        unsigned missing=0;
        for(unsigned i=0;i<2;++i)if(source.item[i]&&!now.item[i])missing|=1u<<i;
        if(!missing){
            perf.note(tried?"PlateV2 original fittings observed":"PlateV2 fittings unchanged");
            *this={};return;
        }
        // Wait for streaming and two independent empty reads. A missing
        // base can supply the other item, so re-check each slot separately.
        due=elapsed+1;
        if(!empty){empty=missing;return;}
        unsigned candidates=missing&empty&~tried;
        if(!candidates){perf.note("PlateV2 missing fitting unresolved, no retry");*this={};return;}
        unsigned i=(candidates&1)?0u:1u;
        auto key=invoke(Fittings::slotOf,{source.item[i]});
        auto live=Plate::sample(vehicle);
        auto driver=invoke(0x8F49AC9944BF22DD,{vehicle.a,vehicle.b,UINT32_MAX});
        if(!key.ok||uint32_t(key.data.a)!=Fittings::slots[i]||!driver.ok||
           (driver.data.valid()&&!(driver.data==invoke(0x6471F11FF69D8A77).data))||
           !original.text.read||original.text.empty()||!live.text.read||original.text.bytes!=live.text.bytes||
           !matches()||Fittings::installed(vehicle,i)!=0||session::stale()){
            perf.note("PlateV2 fit skipped, identity, lettering or slot not verified");*this={};return;
        }
        tried|=1u<<i;
        const auto accepted=invoke(Fittings::fit,{vehicle.a,vehicle.b,source.item[i]});
        perf.note(accepted.ok?"PlateV2 missing source fitting requested":"PlateV2 fitting request failed");
    }
} plateReturn;
