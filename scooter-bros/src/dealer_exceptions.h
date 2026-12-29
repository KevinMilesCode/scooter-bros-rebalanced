#pragma once

namespace dealer {

enum class Grant {Unknown, None, Ganado, Enduro};

namespace grantDetail {
constexpr uint32_t ganadoItem=0xd5f56270, ganadoKit=0xb4afce1f, ganadoSlot=0x73dbb457;
constexpr U ganadoModel=0x65a46d35b8a9cfadULL, enduroModel=0xc63881012176a9d4ULL;
constexpr uint32_t enduroVariant=0xa5e5bbfd, enduroSetup=0x352556dc, storyContext=0x33a36a69;

struct Equipped {
    Ref entity{};
    U epoch=0;
    unsigned watch=0;
};
Equipped enduro{};
std::atomic<unsigned> watch{};
U resetEpoch=0;

bool ready(){
    return session::handle&&!session::stale()&&api->natives.on_script_thread();
}
bool item(uint32_t owner,fleet::Guid id,fleet::Reader::Item& result){
    fleet::Reader::Key address{id};
    return invoke(registry::getItem,{owner,U(&address),U(&result),0}).yes()&&
        result.value.guid==id&&result.scratch[2]==1&&!result.scratch[3];
}
}

void watchGrants(bool start){
    // The existing delivery watch forwards its post results. Odd generations
    // are active, and an off/on cycle invalidates evidence from the prior watch.
    auto& watch=grantDetail::watch;
    const auto current=watch.load();
    if(bool(current&1u)!=start)watch.store(current+1);
}

void resetGrants(){
    using namespace grantDetail;
    const U epoch=session::epoch.load();
    // Equip may run after the save callback but before the first ready tick.
    // Keep a successful observation from that new epoch through the reset.
    if(resetEpoch==epoch||enduro.epoch!=epoch)enduro={};
    if(session::applied==epoch)resetEpoch=epoch;
}

void observeGrant(uintptr_t index,U hash,const U* args,uint32_t count,const U* out){
    using namespace grantDetail;
    const unsigned generation=watch.load();
    if(!(generation&1u)||!session::handle||!args||!out||!(out[0]&255)||
       index<38||index>40||count!=(index==38?4u:5u)||hash!=delivery::hooks[index-38])return;
    const Ref entity{args[0],args[1]};
    if(!entity.valid())return;
    if(entity==enduro.entity)enduro={};
    // Chapter 1 observations pair this exact forced setup with an unregistered
    // Enduro. Copy the full entity reference and verify the model on the tick.
    if(index==39&&uint32_t(args[2])==enduroSetup&&uint32_t(args[3])==storyContext&&
       (args[4]&255)==1)enduro={entity,session::epoch.load(),generation};
}

Grant grant(const fleet::Vehicle& vehicle){
    using namespace grantDetail;
    if(vehicle.row.item!=ganadoItem)return Grant::None;
    fleet::Reader reader;
    const U epoch=session::epoch.load();
    if(!ready()||!vehicle.row.guid.valid()||!vehicle.row.parent.valid()||
       !vehicle.inventory||reader.current()!=vehicle.inventory)return Grant::Unknown;
    fleet::Reader::Item record{};
    if(!item(vehicle.inventory,vehicle.row.guid,record)||
       std::memcmp(&vehicle.row,&record.value,sizeof vehicle.row))return Grant::Unknown;

    Grant result=Grant::None;
    bool found=false;
    for(unsigned i=0;i<=registry::Attachments::limit;++i){
        fleet::Row child{};
        const auto step=reader.child(vehicle.inventory,vehicle.row.guid,i,child);
        if(step==fleet::Search::Step::end)
            return epoch==session::epoch.load()?result:Grant::Unknown;
        if(i==registry::Attachments::limit||step!=fleet::Search::Step::row||!child.guid.valid()||
           child.guid==vehicle.row.guid||!(child.parent==vehicle.row.guid))return Grant::Unknown;
        if(child.slot!=ganadoSlot)continue;
        if(found)return Grant::Unknown;
        found=true;
        if(child.item!=ganadoKit)continue;
        fleet::Reader::Item kit{};
        if(!item(vehicle.inventory,child.guid,kit)||std::memcmp(&child,&kit.value,sizeof child)||
           kit.scratch[0]>1)return Grant::Unknown;
        if(kit.scratch[0]==1)result=Grant::Ganado;
    }
    return Grant::Unknown;
}

Grant liveGrant(const Car& car){
    using namespace grantDetail;
    if(car.model!=ganadoModel&&car.model!=enduroModel)return Grant::None;
    if(!ready()||!car.car.valid())return Grant::Unknown;
    const U epoch=session::epoch.load();
    if(car.model==enduroModel){
        const unsigned generation=watch.load();
        if(!(generation&1u)||!delivery::handles[1])return Grant::Unknown;
        if(enduro.epoch!=epoch||enduro.watch!=generation||!(car.car==enduro.entity))return Grant::None;
        const auto live=get(0xD1F0E9882BD42914,car.car);
        const auto model=get(0x6DEF2C9A2589560C,car.car);
        const auto variant=get(0xDE8970004F3DF5DE,car.car);
        if(!live.yes()||!model.ok||!variant.ok||epoch!=session::epoch.load())return Grant::Unknown;
        return model.data.a==enduroModel&&uint32_t(variant.data.a)==enduroVariant?Grant::Enduro:Grant::None;
    }

    const auto link=VehicleLink::inspectLink(car.car);
    fleet::Guid id{{link.kind,link.group,link.high,link.low}};
    if(!id.valid()||!link.matches(car.owner,id.words))return Grant::Unknown;
    fleet::Reader::Item record{};
    if(!item(link.inventory,id,record)||record.value.item!=ganadoItem||
       epoch!=session::epoch.load())return Grant::Unknown;
    fleet::Vehicle vehicle{};
    vehicle.inventory=link.inventory;
    vehicle.row=record.value;
    return grant(vehicle);
}
}
