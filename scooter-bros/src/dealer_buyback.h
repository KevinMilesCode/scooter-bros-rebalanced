#pragma once

#include "dealer_order.h"

namespace dealer {

struct Buyback {
    const char* quote(const fleet::Roster& roster,const fleet::Vehicle& vehicle,
                      const titles::Record& title,int& offer){
        registry::Attachments attachments;
        return inspect(roster,vehicle,title,offer,attachments);
    }

    bool start(const fleet::Roster& roster,const fleet::Vehicle& vehicle,
               const titles::Record& title,int expected,int balance){
        if(!bank::inDispatch||busy()||blocked||expected<=0||balance<0||balance>999999999-expected)
            return false;
        const U generation=session::epoch.load();
        fleet::Roster actual;
        if(session::stale()||!currentInventory(actual)||!sameGarages(roster,actual))return false;
        const auto* match=actual.find(vehicle.row.guid);
        registry::Attachments attachments;
        int amount=0;
        if(!match||!vehicle.same(*match)||inspect(actual,*match,title,amount,attachments)||
           amount!=expected||funds(false,amount)<amount||bank::balance()!=balance)return false;
        const auto ped=invoke(0x6471F11FF69D8A77);
        if(!ped.ok||!ped.data.valid()||!context(actual,generation,ped.data)||!hasTitle(*match,title))
            return false;

        original=actual;car=*match;receipt=title;parts=attachments;
        epoch=generation;due=amount;before=balance;
        matches=0;next=elapsed+.25;until=elapsed+12;stage=Step::Removing;
        if(request.submit(car))return true;
        notice="Buyback removal unconfirmed. Reload before trying again.";
        blocked=true;stage=Step::Notice;
        return false;
    }

    const char* poll(){
        if(stage==Step::Idle)return nullptr;
        if(stage==Step::Notice){stage=Step::Idle;return notice;}
        if(!bank::inDispatch)return nullptr;
        if(epoch!=session::epoch.load()||session::stale()||elapsed>=until)
            return fail(stage==Step::Credit?"BuckMe payment unconfirmed. Reload before trying again.":
                        "Buyback removal unconfirmed. Reload before trying again.");
        if(elapsed<next)return nullptr;
        next=elapsed+.25;
        // A switch can interrupt the reads after the removal was submitted.
        // Resume on the same story's inventory and account, with either driver.
        if(!context(original,epoch)){matches=0;return nullptr;}
        if(stage==Step::Credit){
            const int actual=bank::balance();
            if(actual<0||actual==before)return nullptr;
            if(actual!=before+due)return fail("Buyback settlement unconfirmed. Reload before trying again.");
            if(!removed())return nullptr;
            if(!session::change(receipt,false,epoch))
                return fail("Buyback settlement unconfirmed. Reload before trying again.");
            const auto* model=registry::bySpec(car.row.item);
            fleet::Roster live{};
            if(!model||!currentInventory(live)||!original.consistent(live,&car)||
               !retireState(receipt.key,model->model,live))perf.note("Carma retained an unverified cache entry.");
            stage=Step::Idle;
            return "Vehicle returned. Buyback paid to BuckMe.";
        }

        if(!removed()){matches=0;return nullptr;}
        if(++matches<2)return nullptr;
        const int room=funds(false,due),actual=bank::balance();
        if(room<0||actual<0||!hasTitle(car,receipt)||!context(original,epoch))return nullptr;
        if(room<due||actual!=before)
            return fail("Vehicle removed. BuckMe payment unconfirmed. Reload before trying again.");

        // Arm settlement before submitting one credit. The final balance and
        // the exact absent row must both agree before retiring the receipt.
        stage=Step::Credit;until=elapsed+6;
        if(funds(true,due)!=due)return fail("BuckMe payment unconfirmed. Reload before trying again.");
        return nullptr;
    }

    bool busy()const{return stage!=Step::Idle;}

    void reset(){
        if(epoch!=session::epoch.load()){
            *this={};
        }else{
            blocked=blocked||busy();
            stage=Step::Idle;
        }
    }

private:
    enum class Step {Idle, Removing, Credit, Notice};
    Step stage=Step::Idle;
    bool blocked=false;
    const char* notice=nullptr;
    U epoch=0;
    double next=0,until=0;
    unsigned matches=0;
    int due=0,before=0;
    fleet::Roster original{};
    fleet::Vehicle car{};
    titles::Record receipt{};
    registry::Attachments parts{};
    registry::Removal request{};

    const char* fail(const char* reason){
        stage=Step::Idle;blocked=true;
        return reason;
    }

    static bool hasTitle(const fleet::Vehicle& vehicle,const titles::Record& title){
        titles::Ledger ledger;
        if(!title.valid()||!titles::identity(vehicle).same(title)||!session::snapshot(ledger))
            return false;
        const int index=ledger.index(title);
        return index>=0&&ledger.entries[index].paid==title.paid;
    }

    static bool context(const fleet::Roster& roster,U generation,Ref driver={}){
        fleet::Reader reader;
        const auto ped=invoke(0x6471F11FF69D8A77);
        return generation==session::epoch.load()&&!session::stale()&&roster.ready()&&ped.ok&&ped.data.valid()&&
            (!driver.valid()||ped.data==driver)&&reader.current()==roster.owner&&
            reader.root(roster.owner)==roster.root&&get(0x18AFB44582A4E077,ped.data).no()&&freeRoam()&&
            !delivery::job.active()&&!checkout.address&&!shop::garage.open()&&!registry::app.sent;
    }

    static bool ordinaryBay(const fleet::Roster& roster,const fleet::Vehicle& vehicle){
        if(!vehicle.ordinaryGarage()||vehicle.setup.fields[9]!=0x20||!garageName(vehicle.property))
            return false;
        for(unsigned i=0;i<roster.parentCount;++i){
            if(!(roster.parents[i]==vehicle.row.parent))continue;
            const auto& location=roster.locations[i];
            const auto size=capacity(location.container);
            return location.collection==0xbad2e902u&&location.kind==0x8d67a626u&&
                location.property==vehicle.property&&location.container==vehicle.container&&
                std::find(bays,bays+size,vehicle.row.slot)!=bays+size;
        }
        return false;
    }

    static bool item(uint32_t owner,fleet::Guid guid,fleet::Reader::Item& out,bool absent=false){
        fleet::Reader::Key key{guid};
        out={};
        const auto result=invoke(registry::getItem,{owner,U(&key),U(&out),0});
        return absent?result.no()&&!out.value.guid.valid():
            result.yes()&&out.value.guid==guid&&out.scratch[2]==1&&!out.scratch[3];
    }

    static const char* readParts(const fleet::Roster& roster,const fleet::Vehicle& vehicle,
                                 registry::Attachments& parts){
        fleet::Reader reader;
        fleet::Reader::Item itemData{};
        constexpr auto unknown="Storage could not be verified. Repark this vehicle.";
        for(unsigned i=0;i<=registry::Attachments::limit;++i){
            fleet::Row row{},nested{};
            const auto step=reader.child(vehicle.inventory,vehicle.row.guid,i,row);
            if(step==fleet::Search::Step::end)
                return !i||parts.hasTrunk?nullptr:unknown;
            if(i==registry::Attachments::limit||step!=fleet::Search::Step::row||
               !row.guid.valid()||!(row.parent==vehicle.row.guid)||!row.item||row.item==UINT32_MAX||
               !row.slot||row.slot==UINT32_MAX||roster.find(row.guid)||roster.hasParent(row.guid)||
               row.guid==roster.root||!item(vehicle.inventory,row.guid,itemData)||
               std::memcmp(&row,&itemData.value,sizeof row))return unknown;
            for(unsigned j=0;j<parts.count;++j)
                if(parts.rows[j].guid==row.guid||parts.rows[j].slot==row.slot)return unknown;
            const bool trunk=row.slot==0x23c538be;
            if(trunk){
                if(!fleet::knownTrunk(row.item))return unknown;
                parts.hasTrunk=true;
            }else if(fleet::knownTrunk(row.item)||!parts.fitted(row))return unknown;
            const auto cargo=reader.child(vehicle.inventory,row.guid,0,nested);
            if(cargo!=fleet::Search::Step::end)
                return trunk&&cargo==fleet::Search::Step::row&&nested.guid.valid()&&nested.parent==row.guid?
                    "Empty the trunk before returning this vehicle.":unknown;
            parts.rows[parts.count++]=row;
        }
        return unknown;
    }

    static bool unloaded(const fleet::Roster& roster,const fleet::Vehicle& target,Ref ped,U model){
        auto clear=[&](Ref entity){
            if(!entity.valid())return !entity.a&&!entity.b;
            const auto exists=get(0xD1F0E9882BD42914,entity);
            if(!exists.ok)return false;
            if(exists.no())return true;
            const auto type=get(0x6DEF2C9A2589560C,entity);
            if(!type.ok||!type.data.a||type.data.a==UINT64_MAX)return false;
            if(type.data.a!=model)return true;
            const auto link=VehicleLink::inspectLink(entity);
            if(!link.known()||link.matches(target.inventory,target.row.guid.words))return false;
            for(unsigned i=0;i<roster.size;++i){
                const auto& neighbor=roster.cars[i];
                if(neighbor.row.item==target.row.item&&link.matches(neighbor.inventory,neighbor.row.guid.words))
                    return true;
            }
            return false;
        };
        const auto last=invoke(0xF4F4E615D069188D);
        const auto seated=invoke(0xE5D157829F6B52FE,{ped.a,ped.b,0});
        if(!last.ok||!seated.ok||!clear(last.data)||!clear(seated.data))return false;
        for(const auto& seen:recent.rows)
            if(seen.car.model==model&&seen.car.car.valid()&&!clear(seen.car.car))return false;

        // The local vehicle table also covers loaded garage and doorway
        // entities that neither the driver lookup nor the recent cache saw.
        alignas(16) U nearby[8]{};
        if(!invoke(0x05DEF27D30079634ULL,{ped.a,ped.b,U(nearby)}).ok)return false;
        const U table=nearby[0];
        U count=0;
        if(!stored::valid(table,40+512*sizeof(Ref))||!readTitle(table+16,&count,8)||count>512)
            return false;
        Ref batch[12]{};
        for(unsigned begin=0;begin<count;begin+=std::size(batch)){
            const unsigned size=std::min<unsigned>(std::size(batch),unsigned(count)-begin);
            if(!readTitle(table+40+begin*sizeof(Ref),batch,size*sizeof(Ref)))return false;
            for(unsigned j=0;j<size;++j)if(!clear(batch[j]))return false;
        }
        U latest=0;
        return readTitle(table+16,&latest,8)&&latest==count;
    }

    static std::optional<int> repair(const fleet::Vehicle& vehicle,U model,int stock){
        if(vehicle.setup.repair()==UINT32_MAX)return {};
        Damage sampled=Damage::unknown;
        uint32_t variant=0;
        for(const auto& seen:recent.rows){
            const auto& measured=seen.car;
            if(!measured.link.matches(vehicle.inventory,vehicle.row.guid.words)||
               seen.time>elapsed||elapsed-seen.time>60)continue;
            if(measured.owner!=vehicle.inventory||measured.model!=model||
               measured.tier==Damage::unknown||!measured.item||measured.item==UINT32_MAX||
               (variant&&(variant!=measured.item||sampled!=measured.tier)))return {};
            variant=measured.item;sampled=measured.tier;
        }
        if(!vehicle.setup.repair()){
            if(sampled!=Damage::unknown&&sampled!=Damage::clean)return {};
            return pricing::repairCost(Damage::clean,stock);
        }
        if(!variant||sampled==Damage::clean||sampled==Damage::unknown)return {};
        delivery::Evidence stored;
        if(!stored.capture({model,vehicle.setup.serial(),variant,vehicle.setup.key()}))return {};
        return pricing::repairCost(sampled,stock);
    }

    const char* inspect(const fleet::Roster& roster,const fleet::Vehicle& vehicle,
                        const titles::Record& title,int& offer,registry::Attachments& attachments)const{
        offer=0;
        if(blocked)return "Buyback unconfirmed. Reload before trying again.";
        if(busy())return "Wait for the current buyback.";
        const U generation=session::epoch.load();
        if(!api->natives.on_script_thread())return "Wait for the vehicle information.";
        const auto ped=invoke(0x6471F11FF69D8A77);
        if(!ped.ok||!ped.data.valid()||!context(roster,generation,ped.data))return "Finish the current service in free roam.";
        const auto* selected=roster.find(vehicle.row.guid);
        if(!selected||!selected->same(vehicle)||!hasTitle(vehicle,title))
            return "Choose a vehicle with a matching Carma purchase receipt.";
        if(!ordinaryBay(roster,vehicle))return "Park this vehicle in a purchased garage first.";
        const auto* spec=registry::bySpec(vehicle.row.item);
        if(!spec||!listing(spec->model)||restoration(vehicle)||grant(vehicle)!=Grant::None)
            return "This registration is unavailable for buyback.";
        if(!unloaded(roster,vehicle,ped.data,spec->model))
            return "Leave the vehicle parked and move away from the garage.";
        fleet::Reader reader;
        fleet::Reader::Item record;
        fleet::Setup setup{};
        if(!item(vehicle.inventory,vehicle.row.guid,record)||
           std::memcmp(&record.value,&vehicle.row,sizeof vehicle.row)||
           !reader.setup(vehicle.inventory,vehicle.row.guid,setup)||
           std::memcmp(&setup,&vehicle.setup,sizeof setup))
            return "Registration changed. Reopen the list.";
        if(const auto* reason=readParts(roster,vehicle,attachments))return reason;
        const int stock=stockdb::listPrice(api->title_base,vehicle.row.item,readTitle);
        const auto repairBill=stock>0?repair(vehicle,spec->model,stock):std::nullopt;
        if(!repairBill)return "Condition unverified. Repair this vehicle and park it again.";
        const int amount=titles::offer(int(title.paid),*repairBill);
        if(amount<=0)return "Repair costs use the full offer. Repair this vehicle before returning it.";
        if(generation!=session::epoch.load()||session::stale())return "Story save changed. Reopen the list.";
        offer=amount;
        return nullptr;
    }

    bool removed()const{
        fleet::Roster now;
        if(!currentInventory(now)||!original.consistent(now,&car))return false;
        for(unsigned i=0;i<original.parentCount;++i){
            unsigned j=0;
            while(j<now.parentCount&&!(now.parents[j]==original.parents[i]))++j;
            if(j==now.parentCount||std::memcmp(&original.locations[i],&now.locations[j],sizeof now.locations[j]))
                return false;
        }
        fleet::Reader::Item record{};
        if(!item(car.inventory,car.row.guid,record,true))return false;
        for(unsigned i=0;i<parts.count;++i)
            if(!item(car.inventory,parts.rows[i].guid,record,true))return false;
        return context(original,epoch);
    }

    static int funds(bool credit,int amount){
        const auto* host=bank::bridge.load();
        if(!host||!bank::inDispatch||session::stale())return -1;
        vise_native_ctx_v1 call{};
        call.size=sizeof call;
        call.arg_count=unsigned(credit);
        if(credit)call.args[0]=unsigned(amount);
        const U native=credit?0x56495345424B4352ULL:0x56495345424B524DULL;
        if(host->invoke_native(host->ctx,native,&call)!=VISE_OK||call.return_count!=1||
           call.returns[0]>INT32_MAX)return -1;
        return int(call.returns[0]);
    }
};

}
