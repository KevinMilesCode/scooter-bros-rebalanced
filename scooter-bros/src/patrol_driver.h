#pragma once

namespace patrol {
namespace ownership {
enum class Status {Waiting,Reading,Street,Protected,Unknown};

bool onRoad(Car& out){
    const auto player=invoke(id::Player);
    if(!player.ok||!player.data.valid())return false;
    const auto vehicle=invoke(id::Using,{player.data.a,player.data.b,0});
    if(!vehicle.ok||!vehicle.data.valid()||!get(id::Exists,vehicle.data).yes()||
       !(driver(vehicle.data)==player.data))return false;
    const auto owner=get(0x5C09919CEC2DCB5D,player.data);
    const auto model=get(0x6DEF2C9A2589560C,vehicle.data);
    if(!owner.ok||!model.ok||!catalog(model.data.a)||!dealer::road(catalog(model.data.a)->spec)||!roadModel(model.data.a))return false;
    const auto variant=get(0xDE8970004F3DF5DE,vehicle.data);
    if(!variant.ok||!uint32_t(variant.data.a)||uint32_t(variant.data.a)==UINT32_MAX)return false;
    out.ped=player.data;
    out.car=vehicle.data;
    out.owner=uint32_t(owner.data.a);
    out.model=model.data.a;
    out.item=uint32_t(variant.data.a);
    out.link=VehicleLink::inspectLink(out.car);
    return !session::stale();
}

fleet::Guid guid(const Car& car){
    return {{car.link.kind,car.link.group,car.link.high,car.link.low}};
}

bool matchingLink(const Car& car,const fleet::Guid& id){
    return id.valid()&&car.link.matches(car.owner,id.words);
}

bool sameDriver(const Car& a,const Car& b){
    return a.ped==b.ped&&a.car==b.car&&a.owner==b.owner&&a.model==b.model&&a.item==b.item&&guid(a)==guid(b);
}

bool exactRow(fleet::Reader& reader,const Car& current,fleet::Vehicle& out){
    const auto* model=catalog(current.model);
    const auto linked=guid(current);
    if(!model||!matchingLink(current,linked)||reader.current()!=current.owner)return false;
    fleet::Reader::Key key{linked};
    fleet::Reader::Item row{};
    fleet::Setup setup{};
    const auto reply=invoke(registry::getItem,{current.owner,U(&key),U(&row),0});
    if(!reply.yes()||!(row.value.guid==linked)||row.scratch[2]!=1||row.scratch[3]||
       row.value.item!=model->spec||!row.value.parent.valid()||!row.value.slot||
       row.value.slot==UINT32_MAX||!reader.setup(current.owner,linked,setup))return false;
    if(!setup.serial()||setup.serial()==UINT32_MAX||!setup.key()||setup.key()==UINT32_MAX||
       setup.serial()==setup.key())return false;
    out.inventory=current.owner;
    out.row=row.value;
    out.setup=setup;
    return true;
}

Status titleStatus(const fleet::Vehicle& car){
    titles::Ledger ledger{};
    if(!session::snapshot(ledger))return Status::Unknown;
    if(dealer::restoration(car))return Status::Protected;
    const auto registration=titles::identity(car);
    for(unsigned i=0;i<ledger.count;++i){
        // A partially matching receipt is ambiguous and also protected.
        if(ledger.entries[i].conflicts(registration))return Status::Protected;
    }
    return Status::Street;
}

struct Proof {
    Car current{};
    fleet::Search search{};
    Status status=Status::Waiting,reported=Status::Waiting;
    double next=0,retry=0;
    U epoch=0;

    void suspend(){
        current={};
        status=reported=Status::Waiting;
        next=retry=0;
        epoch=0;
    }
    void finish(Status result){
        status=result;
        retry=elapsed+2.;
        if(reported==result)return;
        reported=result;
        if(result==Status::Street)perf.note("PatrolV2 registration verified street");
        else if(result==Status::Protected)perf.note("PatrolV2 registration protected");
        else if(result==Status::Unknown)perf.note("PatrolV2 registration unverified");
    }
    Status verify(fleet::Reader& reader)const{
        const auto& vehicle=search.result;
        if(!search.unique()||!matchingLink(current,vehicle.row.guid)||
           current.owner!=vehicle.inventory)return Status::Unknown;
        // A safehouse can be an ordinary registration location. The
        // paid-purchase catalog's list of available properties is separate.
        if(vehicle.site==fleet::Site::impound)return Status::Protected;
        if(!vehicle.validPlace()||!search.ticket.current(reader,search.selection))return Status::Unknown;
        const auto title=titleStatus(vehicle);
        if(title!=Status::Street)return title;
        const auto grant=dealer::liveGrant(current);
        if(grant==dealer::Grant::Unknown)return Status::Unknown;
        if(grant!=dealer::Grant::None)return Status::Protected;
        if(epoch!=session::epoch.load()||session::stale())return Status::Unknown;
        return Status::Street;
    }
    void refresh(){
        next=elapsed+.5;
        Car car{};
        if(!session::handle||!gameFree()||!onRoad(car)){
            current={};
            status=reported=Status::Waiting;
            return;
        }
        const auto now=session::epoch.load();
        if(now!=epoch||!sameDriver(current,car)){
            status=reported=Status::Waiting;
            epoch=now;
        }
        current=car;
        fleet::Reader reader;
        if(status==Status::Street){
            finish(verify(reader));
            return;
        }
        if((status==Status::Protected||status==Status::Unknown)&&elapsed<retry)return;
        if(status!=Status::Reading){
            fleet::Vehicle row{};
            if(!exactRow(reader,current,row)){finish(Status::Unknown);return;}
            const auto title=titleStatus(row);
            if(title!=Status::Street){finish(title);return;}
            const scooter::Identity identity{current.model,row.setup.serial(),current.item,row.setup.key()};
            if(!search.start(current.owner,reader.root(current.owner),identity)){
                finish(Status::Unknown);
                return;
            }
            status=Status::Reading;
        }
        perf.activity|=Perf::Scan;
        search.advance(reader,current.owner,12);
        if(search.ongoing()){next=elapsed+.10;return;}
        finish(verify(reader));
    }
};

Proof proof;
}

void resetDriver(){ownership::proof.suspend();}

void drive(int mode,unsigned chance,double dt){
    auto& proof=ownership::proof;
    if((mode!=1&&mode!=2)||!std::isfinite(dt)||dt<=0||dt>maxGap||session::stale()){
        proof.suspend();
        tick({},false,mode,chance,dt);
        return;
    }
    // Refresh the exact proof on a tick that can qualify, regardless of
    // when the normal half-second cache would have expired.
    const auto& encounter=state.encounter;
    const bool due=proof.status==ownership::Status::Street&&!encounter.rolled&&encounter.first>=0&&
        elapsed>=state.next&&elapsed-encounter.first>=(encounter.parked?roadsideDwell:dwell);
    if(elapsed>=proof.next||due)proof.refresh();
    const bool street=proof.status==ownership::Status::Street&&
        proof.epoch==session::epoch.load()&&!session::stale();
    tick(proof.current,street,mode,chance,dt);
}
}
