#pragma once

namespace registry {
using namespace fleet;
constexpr U getItem=0x3B546F7668FF1710,requestRemoval=0x57630A15EAAA0AC4;
const ModelSpec* bySpec(uint32_t item){
    const ModelSpec* found=nullptr;
    for(const auto& m:models)if(item==m.spec){
        if(found)return nullptr;
        found=&m;
    }
    return found;
}
// Keep the actual deletion separate from calls that read the list or draw it.
struct alignas(16) Removal {
    U descriptor[4]={0,0,0x5c1d1191fbc36cf7ULL,0};
    struct Body {
        U type=0;
        Word reason=0x2580f5bb,empty[2]{},item=0;
        Guid guid{};
        int64_t units=1;
        U pad[2]{};
    } body{};
    static_assert(offsetof(Body,item)==20&&offsetof(Body,guid)==24&&offsetof(Body,units)==40);
    bool submit(const Vehicle& car,U* receipt=nullptr){
        body.type=U(descriptor);body.item=car.row.item;body.guid=car.row.guid;
        auto answer=invoke(requestRemoval,{car.inventory,U(&body)});
        if(!answer.ok||!uint32_t(answer.data.a)||uint32_t(answer.data.a)==UINT32_MAX)return false;
        if(receipt)*receipt=answer.data.a;
        return true;
    }
};
// A trunk is a sibling of the fitted components. The title can return
// those siblings in any order. Only inspect occupancy of storage.
struct Attachments {
    static constexpr unsigned limit=96;
    Row rows[limit]{};
    unsigned count=0;
    bool hasTrunk=false;
    bool same(const Attachments& b)const{
        if(count!=b.count||hasTrunk!=b.hasTrunk)return false;
        // Even an order change requires a fresh review.
        return !std::memcmp(rows,b.rows,count*sizeof(Row));
    }
    bool fitted(const Row& row)const{
        alignas(16) U data[32]{};
        auto result=invoke(0x4023EC4D016F5443ULL,{row.item,U(data)});
        if(!result.yes()||Word(data[0])!=row.item||Word(data[1])!=0x7a5e4819)return false;
        return Word(data[2])&&Word(data[3])&&Word(data[2])!=UINT32_MAX&&Word(data[3])!=UINT32_MAX;
    }
};
struct Registry {
    Reader reader{};
    Search scan{};
    Roster original{};
    Vehicle car{};
    Attachments parts{};
    Ref character{};
    Removal request{};
    bool scrap=false;
    bool creditPending=false;
    int salePrice=0;
    int creditAmount() const {return salePrice?salePrice:250;}
    bool payable() const {return salePrice>0||scrap;}
    int room=-1,creditBefore=-1;
    double checked=-1;
    bool sent=false,uncertain=false;
    unsigned hits=0;
    double next=0,expires=0;
    U generation=0;
    bool enabledNow()const{
        auto& cfg=api->config;
        return cfg.get_bool(cfg.ctx,enabled)&&session::handle&&!session::stale();
    }
    void stopSelection(){
        scan={};original={};car={};parts={};character={};hits=0;salePrice=0;scrap=false;
        next=expires=0;room=creditBefore=-1;checked=-1;creditPending=sent=false;
    }
    void reset(){
        if(sent)uncertain=true;
        stopSelection();
    }
    void start(){stopSelection();generation=session::applied;}
    bool samePlayer(){
        return session::applied==generation&&enabledNow()&&
            invoke(0x6471F11FF69D8A77).data==character&&reader.current()==original.owner&&
            reader.root(original.owner)==original.root;
    }
    bool inventory(Guid guid,Reader::Item& item,bool missing=false){
        Reader::Key k{guid};item={};
        auto r=invoke(getItem,{original.owner,U(&k),U(&item),0});
        if(missing)return r.no()&&!item.value.guid.valid();
        return r.yes()&&item.value.guid==guid&&item.scratch[2]==1&&!item.scratch[3];
    }
    const char* check(Attachments& found){
        if(!car.ordinaryGarage())return "Protected registration.";
        if(sent||uncertain||!enabledNow()||!salesEnabled()||!payable()||
           (scrap&&!wreck())||salePrice<0||salePrice>100000000)return "Offer no longer valid.";
        if(!car.validPlace()||!bySpec(car.row.item)||!car.setup.serial()||!car.setup.key()||
            car.setup.serial()==car.setup.key()||
            car.setup.serial()==UINT32_MAX||car.setup.key()==UINT32_MAX||
            !car.row.guid.valid()||!(car.row.guid.words[2]||car.row.guid.words[3]))return "Registration could not be verified.";
        if(!samePlayer()||!freeRoam()||focus.bound()||!get(0xD1F0E9882BD42914,character).yes()||
           !get(0x18AFB44582A4E077,character).no())return "Available in free roam only.";
        auto seated=invoke(0xE5D157829F6B52FE,{character.a,character.b,0});
        if(!seated.ok||!seated.data.valid())return "Stay in the shop vehicle.";
        {
            auto seats=invoke(0x8F49AC9944BF22DD,{seated.data.a,seated.data.b,UINT32_MAX});
            if(!seats.ok||!(seats.data==character)||!get(shop::Garage::stopped,seated.data).yes())
                return "Stay in the shop vehicle.";
        }
        // A witnessed wreck returned to Shore Court by Scooter Bros had
        // status 4020. Never infer a wreck, relax
        // the loaded-vehicle guard based on the status bit by itself.
        if(!car.storedForRelease()){
            if(car.setup.fields[9]!=0x4020||!car.ordinaryGarage())
                return "Park this vehicle in storage first.";
            if(!scrap||!wreck())return "Wreck could not be verified.";
        }
        if(delivery::job.active()||checkout.address||shop::garage.open())return "Finish the current service first.";
        const auto modelId=bySpec(car.row.item)->model;
        auto clearOf=[&](Ref handle){
            if(!handle.valid())return true;
            auto live=get(0xD1F0E9882BD42914,handle);
            if(!live.ok)return false;
            if(live.no())return true;
            const auto model=get(0x6DEF2C9A2589560C,handle);
            if(!model.ok||!model.data.a||model.data.a==UINT64_MAX)return false;
            if(model.data.a!=modelId)return true;
            const auto link=VehicleLink::inspectLink(handle);
            if(!link.known()||link.inventory!=car.inventory||link.matches(car.inventory,car.row.guid.words))return false;
            // Another car of the same model is harmless only when its
            // different registration can be identified in this same roster.
            for(unsigned i=0;i<original.size;i++){
                const auto& other=original.cars[i];
                if(other.row.item==car.row.item&&link.matches(other.inventory,other.row.guid.words))return true;
            }
            return false;
        };
        auto lastCar=invoke(0xF4F4E615D069188D);
        if(!lastCar.ok)return "Vehicle status is unavailable.";
        if(!clearOf(lastCar.data))return "Move away from the parked car first.";
        for(const auto& row:recent.rows){
            if(row.car.owner!=car.inventory||row.car.model!=modelId||row.car.car==lastCar.data)continue;
            if(!clearOf(row.car.car))return "Move away from the parked car first.";
        }
        Reader::Item record{};
        Setup actual{};
        if(!inventory(car.row.guid,record)||record.value.item!=car.row.item||
           !(record.value.parent==car.row.parent)||record.value.slot!=car.row.slot||
           !reader.setup(car.inventory,car.row.guid,actual)||std::memcmp(&actual,&car.setup,sizeof actual))
            return "Registration changed. Reopen the list.";
        found={};
        constexpr auto blocked="Cannot verify attached items.";
        for(unsigned i=0;i<=Attachments::limit;++i){
            Row child{},nested{};
            const auto step=reader.child(original.owner,car.row.guid,i,child);
            if(step==Search::Step::end){
                return !i||found.hasTrunk?nullptr:blocked;
            }
            if(i==Attachments::limit||step!=Search::Step::row||!child.guid.valid()||
               !(child.parent==car.row.guid)||child.guid==car.row.guid||!child.item||!child.slot||
               child.item==UINT32_MAX||child.slot==UINT32_MAX||original.find(child.guid)||
               original.hasParent(child.guid)||child.guid==original.root||
               !inventory(child.guid,record)||std::memcmp(&child,&record.value,sizeof child))return blocked;
            for(unsigned j=0;j<i;++j)
                if(found.rows[j].guid==child.guid||found.rows[j].slot==child.slot)return blocked;
            const bool storage=child.slot==0x23c538be;
            if(storage){
                if(found.hasTrunk||!knownTrunk(child.item))return blocked;
                found.hasTrunk=true;
            }else if(knownTrunk(child.item)||!found.fitted(child))return blocked;
            const auto sub=reader.child(original.owner,child.guid,0,nested);
            if(sub!=Search::Step::end)return storage&&sub==Search::Step::row?"Empty the trunk first.":blocked;
            found.rows[found.count++]=child;
        }
        return blocked;
    }
    bool wreck()const{
        if(!car.ordinaryGarage()||!car.setup.repair())return false;
        const auto* model=bySpec(car.row.item);
        if(!model)return false;
        unsigned matches=0;
        for(const auto& e:recent.rows){
            if(!e.car.link.matches(car.inventory,car.row.guid.words))continue;
            if(e.car.owner!=car.inventory||e.car.model!=model->model||elapsed<e.time||
               elapsed-e.time>300||e.car.tier!=Damage::totaled)return false;
            ++matches;
        }
        return matches==1;
    }
    int banking(bool pay){
        auto* h=bank::bridge.load();
        if(!h||!bank::inDispatch||session::stale())return -1;
        vise_native_ctx_v1 ctx{};ctx.size=sizeof ctx;
        ctx.arg_count=pay?1:0;
        if(pay)ctx.args[0]=creditAmount();
        auto native=pay?0x56495345424B4352ULL:0x56495345424B524DULL;
        if(h->invoke_native(h->ctx,native,&ctx)!=VISE_OK||ctx.return_count!=1||
           ctx.returns[0]>INT32_MAX)return -1;
        return int(ctx.returns[0]);
    }
    void creditUnconfirmed(){
        sent=creditPending=false;creditBefore=-1;uncertain=true;

        show("Slot released. Payment unconfirmed.");
        show("Check BuckMe for %s. No retry.",invoice::Dollars(creditAmount()).s);
    }
    void bankTick(){
        if(!payable()||!enabledNow()||generation!=session::applied)return;
        const int due=creditAmount();
        if(creditPending&&sent){
            if(!samePlayer()||elapsed>=expires){creditUnconfirmed();return;}
            if(creditBefore<0){
                const int cash=bank::balance();
                if(cash<0||cash>999999999-due||banking(false)<due){creditUnconfirmed();return;}
                // Arm the receipt before the request. No return value authorizes
                // a retry, including a timeout or a credit which posts late.
                creditBefore=cash;next=elapsed+.15;
                if(banking(true)!=due){creditUnconfirmed();return;}
                perf.note(salePrice?"SaleV1 credit requested, waiting for BuckMe":"RegistryV2 scrap credit requested, waiting for BuckMe");
                return;
            }
            if(elapsed<next)return;
            next=elapsed+.15;
            const int cash=bank::balance();
            if(cash<0||cash==creditBefore)return;
            if(cash!=creditBefore+due){creditUnconfirmed();return;}
            // The exact vehicle and its attachments were absent on both
            // removal checks. Retire any Carma receipt, keeping lifetime spend.
            session::change(titles::identity(car),false,generation);
            creditPending=sent=false;creditBefore=-1;
            if(salePrice){

                show("Sold | %s paid to BuckMe.",invoice::Dollars(due).s);
            }else{

                perf.note("RegistryV2 scrap credit observed=250");
                show("Vehicle scrapped for $250.");
            }
            stopSelection();
        }else if(!sent&&elapsed-checked>.25){
            room=banking(false);checked=elapsed;
        }
    }
    bool remove(U* receipt=nullptr){
        // Only after a final confirmation and revalidation of the full roster.
        if(!salesEnabled())return false;
        if(!payable()||!car.ordinaryGarage()||sent||uncertain||!request.submit(car,receipt)){
            uncertain=true;return false;
        }
        sent=true;hits=0;expires=elapsed+12;next=elapsed+1.5;scan={};

        perf.note("RegistryV1 one removal sent");
        return true;
    }
    void poll(){
        if(creditPending){
            if(!samePlayer()||elapsed>=expires)creditUnconfirmed();
            return;
        }
        if(!samePlayer()||elapsed>expires){
            sent=false;uncertain=true;
            show("Removal unconfirmed. Check storage.");return;
        }
        if(elapsed<next)return;
        if(!scan.ongoing())scan.startAll(original.owner,original.root);
        scan.advance(reader,original.owner,16);
        if(scan.ongoing())return;
        Reader::Item temp{};
        bool gone=original.consistent(scan.roster,&car)&&inventory(car.row.guid,temp,true)&&samePlayer();
        for(unsigned i=0;gone&&i<parts.count;++i)gone=inventory(parts.rows[i].guid,temp,true);
        hits=gone?hits+1:0;next=elapsed+.25;
        if(hits<2)return;
        for(auto& row:recent.rows)
            if(row.car.link.matches(car.inventory,car.row.guid.words))row={};
        creditPending=true;creditBefore=-1;expires=elapsed+6;
    }
    void tick(){if(sent)poll();}
} app;
}
