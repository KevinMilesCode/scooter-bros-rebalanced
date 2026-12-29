#pragma once
// Build 1794606036. These script handlers apply the title's stored
// vehicle state to the new entity. The low bit of the final argument
// skips part damage, deformation, decals and wheels together. Leave
// the title in charge of spawning, location checks, funds and delivery.
namespace delivery {
constexpr U hooks[]={0x14E5F2782BB15189,0x0BD67FB8D7739376,0x0C9944B00BBAAA5B};
U handles[3]{};
bool supported(){
    constexpr uint8_t signature[]={0x41,0xf6,0xc0,1,0x75,0x3b,0xa8,0x40,0x74,0x0a};
    uint8_t code[sizeof signature]{};
    return handles[0]&&handles[1]&&handles[2]&&
        readTitle(api->title_base+0x57dfeaa,code,sizeof code)&&!std::memcmp(code,signature,sizeof code);
}
bool eligible(const Car& car){
    return car.drivable&&(car.tier==Damage::cosmetic||car.tier==Damage::moderate||car.tier==Damage::severe);
}
struct Evidence {
    stored::Snapshot parts{};
    bool capture(scooter::Identity id){
        return supported()&&stored::lookup(api->title_base,id,readTitle,parts)&&
            parts.match==stored::Snapshot::save&&parts.spec==id.variant&&parts.count&&
            (parts.flags&0xcc)==0xcc;
    }
    bool current(scooter::Identity id)const{
        Evidence now{};
        if(!now.capture(id)||now.parts.count!=parts.count||now.parts.preset!=parts.preset)return false;
        for(unsigned i=0;i<parts.count;++i){
            auto value=now.parts.find(parts.parts[i].key);
            if(!value||*value!=parts.parts[i].damage)return false;
        }
        return true;
    }
};
struct Order {
    scooter::Identity id{};
    Evidence before{};
    uint32_t owner=0;
    double expires=0;
    bool asIs=false;
    Plate original{};
    bool active()const{return id.valid()&&elapsed<expires&&!session::stale();}
} job;
#include "plate_fit.h"
// Compare the entity given to the restore routine, not whichever car
// the player happens to enter next. The part native reads the same raw
// float that the stored-state serializer writes. This cannot prove paint
// or exact geometry from the health numbers.
struct Audit {
    Ref car{};
    double due=0;
    Order order{};
    void check(){
        if(!car.valid()||elapsed<due)return;
        Ref v=car;car={};
        if(!order.active()||fleet::Reader{}.current()!=order.owner||
           !get(0xD1F0E9882BD42914,v).yes()||
           get(0x6DEF2C9A2589560C,v).data.a!=order.id.model||
           uint32_t(get(0xDE8970004F3DF5DE,v).data.a)!=order.id.variant){
            perf.note("DeliveryV1 comparison_unavailable");return;
        }
        Plate::sample(v).report("delivery-after",order.original);
        unsigned same=0,read=0;
        auto& list=order.before.parts;
        for(unsigned i=0;i<list.count;++i){
            auto entry=list.parts[i];
            auto got=invoke(0x3AF90116C7183177,{v.a,v.b,entry.key});
            if(!got.ok)continue;
            float raw=0;std::memcpy(&raw,&got.data.a,4);
            if(!std::isfinite(raw)||raw<0)continue;
            ++read;
            if(raw==entry.damage)++same;
            else if(read-same<=6){
                char diff[132];
                std::snprintf(diff,sizeof diff,"DeliveryV2 part=%08x before=%.7g after=%.7g",
                    entry.key,entry.damage,raw);
                perf.note(diff);
            }
        }
        char note[176];
        std::snprintf(note,sizeof note,"DeliveryV1 record=%u matching_damage=%u read=%u expected=%u engine=%.4f body=%.4f tank=%.4f",
            order.id.serial,same,read,list.count,get(0xBC4DDF7E6F240053,v).fraction(),
            get(0x81CC3E91BDEEC47A,v).fraction(),get(0x92AF6741E1A564CA,v).fraction());
        perf.note(note);
        *this={};
    }
} audit;
#include "handoff.h"
void reset(){handoff.clear();job={};audit={};plateReturn={};}
void tick(){
    audit.check();plateReturn.check();handoff.poll();
    if(job.id.valid()&&!job.active()){
        perf.note("DeliveryV1 window_closed no_matching_state_call");
        handoff.clear();job={};
    }
}
// PengVIn watches script calls only. Reissue a single call through
// invoke using copied cells. No writes to the caller's arguments.
bool apply(uintptr_t index,U hash,const U* a,uint32_t n,U* out){
    static thread_local bool inside=false;
    if(inside||!job.active()||!job.asIs||!useApp()||!api->config.get_bool(api->config.ctx,enabled)||index<38||index>=41||
       !a||!out||n!=(index==38?4u:5u)||hash!=hooks[index-38]||
       uint32_t(a[2])!=job.id.saveKey||!Ref{a[0],a[1]}.valid())return false;
    const auto order=job;
    handoff.clear();job={};
    char line[164];
    std::snprintf(line,sizeof line,"DeliveryV1 record=%u as_is=%d route=%u flags=%u",
        order.id.serial,int(order.asIs),unsigned(index-38),unsigned(a[n-1]&255));
    perf.note(line);
    if(!order.asIs||fleet::Reader{}.current()!=order.owner||session::stale())return false;
    const Ref entity{a[0],a[1]};
    if(get(0x6DEF2C9A2589560C,entity).data.a!=order.id.model||
       uint32_t(get(0xDE8970004F3DF5DE,entity).data.a)!=order.id.variant||session::stale())return false;
    Plate::sample(entity).report("script-before",order.original);
    audit={entity,elapsed+1,order};
    if(!(a[n-1]&1))return false;
    if(!order.before.current(order.id)){
        perf.note("DeliveryV1 stored_damage_changed");return false;
    }
    alignas(16) U args[5]{},result[2]{};
    std::memcpy(args,a,n*sizeof(U));
    args[n-1]&=~U(1);
    inside=true;
    ++perf.calls;
    bool invoked=api->natives.invoke(hash,args,n,result,2);
    inside=false;
    // The setup handlers consume a setup handle. Never replay them twice.
    out[0]=invoked?result[0]:0;
    perf.note(!invoked?"DeliveryV1 invoke_failed":(out[0]&255)?
        "DeliveryV1 damage_requested result=1":"DeliveryV1 damage_requested result=0");
    return true;
}
}
