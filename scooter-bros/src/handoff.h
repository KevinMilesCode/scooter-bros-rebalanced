#pragma once
// Single-order cache for a native Scooter Bros handoff that bypasses
// the script restore handlers. Only handle the new key returned
// by the game. Never delete the source key or store engine pointers.
// STORE_VEHICLE_STATE captures a one-order damage record with bit 32.
// The native restore checks this bit before touching the car. Release it
// using its matching routine, never the general inventory removal API.
constexpr U makeCopy=0x22F74E670A7452D6ULL,discardCopy=0x18E5C2204FFA7A1FULL;
constexpr U damageState=0x1000000fcULL;
static_assert((damageState&2)==0,"Never copy plate text during a damage restore");
struct Handoff {
    uint32_t key=0;
    fleet::Guid guid{};
    Fittings fittings{};
    double next=0,checkBalance=0;
    int before=-1,expected=0;
    bool paid=false;
    unsigned stage=0;
    void waiting(unsigned n,const char* message){if(n>stage){stage=n;perf.note(message);}}
    uint64_t epoch=0;
    bool valid()const{return key&&!session::stale()&&epoch==session::epoch.load();}
    // Verify the new key and the exact damage-only state type before release.
    bool ours(scooter::Identity id,const Evidence& snap)const{
        if(!valid()||key==id.serial||key==id.saveKey)return false;
        id.saveKey=key;
        Evidence v;
        return v.capture(id)&&v.parts.flags==damageState&&v.parts.preset==snap.parts.preset;
    }
    void clear(){
        if(valid()&&api->natives.on_script_thread()&&ours(job.id,job.before)){
            const auto old=key;key=0;
            if(!invoke(discardCopy,{old}).ok)perf.note("HandoffV1 temporary cache release unavailable");
        }
        *this={};
    }
    bool save(const Car& live,fleet::Guid registration,int cash,uint32_t amount){
        if(key||!job.active()||!job.asIs||!registration.valid()||!amount||
           amount>1000100||cash<int(amount)||!api->natives.exists||
           !api->natives.exists(makeCopy)||!api->natives.exists(discardCopy)||
           !api->natives.exists(hooks[0]))return false;
        const auto id=job.id;
        Car source{};
        if(!inspect(source,&id,live.car)||source.owner!=job.owner||source.tier!=live.tier||!eligible(source)){
            perf.note("HandoffV1 source no longer live");return false;
        }
        if(!source.link.matches(job.owner,registration.words)){
            perf.note("HandoffV1 source registration mismatch");return false;
        }
        stored::Index pool{};
        if(!readTitle(api->title_base+stored::poolRva,&pool,sizeof pool)||
           !pool.count||pool.count>pool.limit||pool.count>=49||pool.limit>1024||session::stale()){
            perf.note("HandoffV2 no verified space for temporary damage");return false;
        }
        // Source registration and stored part values have already been
        // re-read for this exact confirmation. Request a restorable damage state.
        const auto started=session::epoch.load();
        if(session::stale())return false;
        fittings=Fittings::inspect(source.car,"source");
        char condition[126];
        std::snprintf(condition,sizeof condition,"DeliveryV2 source engine=%.4f body=%.4f tank=%.4f",source.engine,source.body,source.tank);
        perf.note(condition);
        job.original=Plate::sample(source.car);
        job.original.report("delivery-source",{});
        const auto copy=invoke(makeCopy,{source.car.a,source.car.b});
        if(!copy.ok||!uint32_t(copy.data.a)||uint32_t(copy.data.a)==UINT32_MAX||
           uint32_t(copy.data.a)==id.saveKey||uint32_t(copy.data.a)==id.serial){
            perf.note("HandoffV2 temporary state creation failed");return false;
        }
        key=uint32_t(copy.data.a);epoch=started;
        auto temp=id;temp.saveKey=key;
        if(!ours(id,job.before)||!job.before.current(temp)){
            perf.note("HandoffV1 copy differs from parked damage");clear();return false;
        }
        Plate::sample(source.car).report("delivery-copy",job.original);
        before=cash;expected=int(amount);guid=registration;next=elapsed;
        perf.note("HandoffV3 restorable damage copy verified");
        return true;
    }
    // For a paid repair, observe the returned fittings only. No retained
    // state, respawn, teleport, scripted fade, second charge or damage write.
    void watchRepair(const Car& source,fleet::Guid registration,int cash,uint32_t amount){
        if(key||job.asIs||!job.active()||!registration.valid()||!amount||
           amount>101000100||cash<int(amount))return;
        if(!source.car.valid()||source.owner!=job.owner||
           !source.link.matches(job.owner,registration.words)||session::stale())return;
        fittings=Fittings::inspect(source.car,"repair-source");
        job.original=Plate::sample(source.car);
        job.original.report("repair-source",{});
        if(!fittings.known()||session::stale())return;
        before=cash;expected=int(amount);guid=registration;next=elapsed;epoch=session::applied;
    }
    bool watching()const{
        return job.asIs?valid():!key&&expected>0&&guid.valid()&&epoch==session::epoch.load()&&!session::stale();
    }
    void money(){
        if(!watching()||paid||!job.active()||elapsed<checkBalance)return;
        checkBalance=elapsed+.15;
        int cash=bank::balance();
        if(cash<0||cash==before)return;
        if(before-cash!=expected){
            perf.note("HandoffV1 balance mismatch");clear();job={};return;
        }
        paid=true;
        perf.note("HandoffV1 fare matched");
    }
    // The courier can hand over an already registered car before it
    // becomes the player's "last vehicle". Enumerate only during this
    // paid order. No screen direction or proximity ranking implies ownership.
    static constexpr U nearbyId=0x05DEF27D30079634;
    unsigned cursor=0;
    bool foundNearby=false,driverSeen=false;
    Ref tracked{};
    bool registered(Ref car)const{
        return car.valid()&&get(0xD1F0E9882BD42914,car).yes()&&
            get(0x6DEF2C9A2589560C,car).data.a==job.id.model&&
            uint32_t(get(0xDE8970004F3DF5DE,car).data.a)==job.id.variant&&
            VehicleLink::inspectLink(car).matches(job.owner,guid.words);
    }
    Ref nearby(Ref ped,Ref skip){
        if(!api->natives.exists||!api->natives.exists(nearbyId))return {};
        alignas(16) U out[8]{};
        if(!invoke(nearbyId,{ped.a,ped.b,U(out)}).ok)return {};
        const U table=out[0];
        U count=0;
        if(!stored::valid(table,40+512*16)||!readTitle(table+16,&count,8)||
           !count||count>512)return {};
        Ref batch[12]{};
        static_assert(sizeof(Ref)==16);
        if(cursor>=count)cursor=0;
        unsigned n=std::min(12u,unsigned(count)-cursor);
        if(!readTitle(table+40+sizeof(Ref)*cursor,batch,sizeof(Ref)*n))return {};
        cursor=cursor+n<count?cursor+n:0;
        for(unsigned i=0;i<n;++i){
            if(batch[i]==skip||!registered(batch[i]))continue;
            if(!foundNearby){perf.note("HandoffV2 nearby registration matched on foot");foundNearby=true;}
            return batch[i];
        }
        return {};
    }
    void poll(){
        if(!watching()||!paid||!job.active()||elapsed<next)return;
        next=elapsed+.1;
        if(fleet::Reader{}.current()!=job.owner){clear();job={};return;}
        const auto ped=invoke(0x6471F11FF69D8A77).data;
        if(!ped.valid()||!freeRoam())return;
        const auto seat=invoke(0xE5D157829F6B52FE,{ped.a,ped.b,0});
        if(!seat.ok)return;
        const bool seated=seat.data.valid();
        Ref car=seat.data;
        const char* route="player";
        waiting(1,"HandoffV1 waiting for returned vehicle");
        if(seated){
            if(!registered(car))return;
        }else if(registered(tracked)){
            car=tracked;route="nearby";
        }else{
            tracked={};
            car=invoke(0xF4F4E615D069188D).data;
            route="last";
            if(!registered(car)){
                tracked=car=nearby(ped,car);route="nearby";
                if(!car.valid())return;
            }
        }
        auto driver=invoke(0x8F49AC9944BF22DD,{car.a,car.b,UINT32_MAX});
        if(!driver.ok)return;
        if(seated?!(driver.data==ped):driver.data.valid()){
            if(!driverSeen){perf.note("HandoffV2 waiting for driver seat to clear");driverSeen=true;}
            return;
        }
        if(stage<3){
            Plate::sample(car).report("delivery-arrival",job.original);
            Fittings::inspect(car,"arrival");
        }
        waiting(3,"HandoffV1 registration matched, checking condition");
        // Do not overwrite new damage, or replay over a car that kept it.
        if(!get(0x18AFB44582A4E077,car).no()||get(0x81CC3E91BDEEC47A,car).fraction()<.9999f||
           get(0xBC4DDF7E6F240053,car).fraction()<.9999f||get(0x92AF6741E1A564CA,car).fraction()<.9999f)return;
        if(!job.asIs){
            if(watching()&&registered(car)){
                plateReturn={car,job.id,job.owner,guid,fittings,job.original,elapsed+1,elapsed+6};
                perf.note("PlateV2 repair arrival verified, no damage replay");
                clear();job={};
            }
            return;
        }
        auto temp=job.id;temp.saveKey=key;
        if(!ours(job.id,job.before)||!job.before.current(temp)||!valid()){
            perf.note("HandoffV1 cache changed");clear();job={};return;
        }
        waiting(4,"HandoffV1 health reset, checking individual parts");
        for(unsigned i=0;i<job.before.parts.count;i++){
            auto got=invoke(0x3AF90116C7183177,{car.a,car.b,job.before.parts.parts[i].key});
            float damage=0;std::memcpy(&damage,&got.data.a,4);
            if(!got.ok||damage!=0.f)return;
        }
        if(!valid()||!registered(car))return;
        char detail[128];
        std::snprintf(detail,sizeof detail,"HandoffV2 source=%s seated=%d delay_ms=%d",route,int(seated),
                      int((elapsed+45-job.expires)*1000));
        perf.note(detail);
        // RESTORE argument 2 skips the extra visual setup. The state
        // type itself excludes the separate plate text copy (flag 0x02).
        const auto result=invoke(hooks[0],{car.a,car.b,key,2});
        perf.note(result.yes()?"HandoffV3 restore accepted":"HandoffV3 restore refused");
        if(fittings.known()&&valid())plateReturn={car,job.id,job.owner,guid,fittings,job.original,elapsed+1,elapsed+6};
        audit={car,elapsed+1,job};
        clear();job={};
    }
} handoff;
