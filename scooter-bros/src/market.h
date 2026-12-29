#pragma once
#include "showroom.h"
#include "dealer_ui.h"
#include "dealer_buyback.h"

const char* titleLabel(const fleet::Vehicle& v){
    titles::Ledger ledger;
    if(!dealer::road(v.row.item)||!session::snapshot(ledger))return nullptr;
    const auto id=titles::identity(v,1);
    if(!id.valid())return nullptr;
    if(ledger.index(id)>=0||dealer::restoration(v))return "Clean title";
    for(unsigned j=0;j<ledger.count;++j)if(ledger.entries[j].conflicts(id))return nullptr;
    switch(dealer::grant(v)){
        case dealer::Grant::None:return "Street registration";
        case dealer::Grant::Ganado:case dealer::Grant::Enduro:return "Clean title";
        default:return nullptr;
    }
}
namespace market {
uint32_t enabled=0,checks=0,chance=0;
bool available=false;
void install(){
    auto& c=api->config;
    auto s=[](const char* t){return pengvin_utf8_t{reinterpret_cast<const uint8_t*>(t),std::strlen(t)};};
    enabled=c.register_bool(c.ctx,s("carma"),s("Carma"),
        s("Browse new vehicles on the phone. Buying requires BuckMe and a purchased garage."),true,nullptr,0);
    if(c.register_choice&&c.get_choice){
        const pengvin_utf8_t modes[]={s("Off"),s("Observe only"),s("Pursuit")};
        checks=c.register_choice(c.ctx,s("plate_checks"),s("Police plate checks"),
            s("Officers behind you can check a street registration. Observe only records checks without adding a wanted level."),
            modes,3,2,nullptr,0);
        chance=c.register_int(c.ctx,s("plate_chance"),s("Plate check risk (%)"),
            s("Three seconds of clear rear visibility. Parked roadside patrols check sooner at five times this chance, up to 100%."),5,0,100,1,nullptr,0);
    }
    available=enabled&&dealerui::install();
}
struct Account {
    dealer::Order order{};
    dealer::Buyback buyback{};
    dealerui::Info info{};
    dealerui::Action queued{};
    fleet::Search search{};
    dealer::Map garages{};
    titles::Ledger ledger{};
    bool visible=false;
    // Loyalty belongs to the loaded story, never a protagonist's phone.
    // Queue only a committed order. Reading a save cannot enqueue a notice.
    carma::Milestone pending=carma::Milestone::none;
    carma::Milestone nextNotice=carma::Milestone::none;
    uint64_t noticeEpoch=0;
    double notifyAfter=0;
    void enqueue(carma::Milestone reached,uint64_t epoch){
        if(reached==carma::Milestone::none)return;
        if(noticeEpoch!=epoch)pending=nextNotice=carma::Milestone::none;
        if(pending==carma::Milestone::none)pending=reached;
        else if(pending!=reached)nextNotice=reached;
        noticeEpoch=epoch;notifyAfter=elapsed+.6;
    }
    void announce(){
        if(pending==carma::Milestone::none)return;
        if(noticeEpoch!=session::epoch.load()||session::stale()||!on()){
            pending=nextNotice=carma::Milestone::none;return;
        }
        if(visible||busy()||dealerui::open()){notifyAfter=elapsed+.6;return;}
        if(elapsed<notifyAfter||alertPending)return;
        pengvin_phone_state_t state{};state.size=sizeof state;
        if(!api->phone.state||!api->phone.state(api->phone.ctx,&state)||
           ((state.flags&PENGVIN_PHONE_STATE_HOME)||state.open)){
            notifyAfter=elapsed+.4;return;
        }
        if(!freeRoam()){notifyAfter=elapsed+1;return;}
        const char* msg=carma::message(pending);
        pending=nextNotice;nextNotice=carma::Milestone::none;
        if(pending!=carma::Milestone::none)notifyAfter=elapsed+6;
        if(objectiveNotice(msg))perf.note("MarketV2 shared milestone displayed");
        else show("%s",msg);
    }
    unsigned inspectNext=0;
    double retryAt=0,readAt=0;
    uint64_t revision=0;
    bool busy()const{return queued.model||order.busy()||buyback.busy();}
    bool on()const{return available&&api->config.get_bool(api->config.ctx,enabled);}
    void refresh(){
        int balance=info.balance;const char* status=info.status;
        info={};info.balance=balance;info.status=status;info.revision=++revision;
        search={};garages={};inspectNext=0;retryAt=readAt=0;
    }
    void reset(){
        if(!available)return;
        dealerui::reset();pending=nextNotice=carma::Milestone::none;
        bool blocked=order.epoch==session::epoch.load()&&(order.blocked||order.stage>=dealer::Order::Assigning);
        order={};order.blocked=blocked;order.epoch=session::epoch.load();
        buyback.reset();queued={};visible=false;info={};refresh();
    }
    void scan(){
        if(info.ready||elapsed<retryAt)return;
        fleet::Reader reader;
        if(!search.ongoing()){
            auto owner=reader.current();
            if(!owner||!search.startAll(owner,reader.root(owner))){retryAt=elapsed+1;return;}
        }
        if(!search.roster.ready()){
            search.advance(reader,reader.current(),20);
            if(search.ongoing())return;
        }
        auto& roster=search.roster;
        if(!roster.ready()||!garages.build(roster)||!session::snapshot(ledger)){
            retryAt=elapsed+1;return;
        }
        info.history=ledger.history;info.garage=garages.owned;
        if(dealer::receiptRoom(roster,ledger)){
            info.free=garages.count;
            for(unsigned i=0;i<info.free;++i){
                auto& b=garages.bays[i];
                info.bays[i]={dealer::garageName(b.property),b.number};
            }
        }else info.storageBlock=ledger.count>=titles::maximum?"Carma receipt limit reached. Return a Carma vehicle first.":
            "Vehicle limit reached. Sell a stored vehicle first.";
        info.ready=true;
        char message[128];
        std::snprintf(message,sizeof message,"MarketV2 inventory vehicles=%u bays=%u owned=%d receipts=%u",roster.size,info.free,info.garage,ledger.count);
        perf.note(message);
    }
    void offers(){
        auto& roster=search.roster;
        if(!info.ready||!ledger.count)return;
        while(inspectNext<roster.size&&info.count<ledger.count){
            const auto& v=roster.cars[inspectNext++];
            auto i=ledger.index(titles::identity(v));auto* row=registry::bySpec(v.row.item);
            if(i<0||!row)continue;
            auto& item=info.owned[info.count++];
            item={row->model,v.setup.serial(),int(ledger.entries[i].paid),0,nullptr};
            if(v.ordinaryGarage()&&dealer::garageName(v.property)){
                for(unsigned bay=0;bay<dealer::capacity(v.container);++bay)
                    if(dealer::bays[bay]==v.row.slot)item.parked={dealer::garageName(v.property),bay+1};
            }
            item.reason=buyback.quote(roster,v,ledger.entries[i],item.offer);
            if(item.reason)perf.note(item.reason);
            // Incremental discovery keeps the highlighted car by serial.
            for(unsigned j=info.count-1;j&&dealerui::ui::earlierPurchase(info.owned[j],info.owned[j-1]);--j)
                std::swap(info.owned[j],info.owned[j-1]);
            return;
        }
    }
    void tick(){
        if(!available)return;
        bool active=on(),open=active&&dealerui::open();
        if(open&&!visible&&!busy()){info={};refresh();}
        visible=open;
        if(open){
            if(!busy()){scan();offers();}
            pengvin_pad_t pad{};
            info.pad=api->input.pad_state&&api->input.pad_state(0,&pad);
            info.busy=busy();
        }
        const auto action=dealerui::tick(info,active);
        if(!busy()&&action.model){queued=action;info.status=nullptr;info.busy=true;}
        if(!action.model&&action.serial==UINT32_MAX)info.status=nullptr;
    }
    int balance()const{
        auto c=chapter::current();
        return !c||c==chapter::first?-1:bank::balance();
    }
    bool submit(dealerui::Action a){
        if(!info.ready||info.revision!=a.revision||a.price<=0||info.balance<0||
           !on()||!dealerui::open()||session::stale()||balance()!=info.balance)return false;
        const auto& roster=search.roster;
        if(a.serial){
            for(unsigned i=0;i<roster.size;++i){
                const auto& v=roster.cars[i];
                auto* row=registry::bySpec(v.row.item);
                if(!row||row->model!=a.model||v.setup.serial()!=a.serial)continue;
                auto at=ledger.index(titles::identity(v));
                return at>=0&&buyback.start(roster,v,ledger.entries[at],a.price,info.balance);
            }
            return false;
        }
        auto* car=dealer::listing(a.model);
        return car&&(!car->memberPrice||info.history.premium())&&car->total(info.history.premium())==a.price&&a.bay<info.free&&
            order.begin(*car,garages.bays[a.bay],roster,info.balance,a.finish,a.price);
    }
    void settle(){
        if(!available)return;
        announce();
        if(!busy()&&!visible)return;
        const char* result=nullptr;
        if(queued.model){
            auto action=queued;queued={};
            if(!submit(action)&&!buyback.busy())result="Order unavailable. Check your garage and BuckMe in free roam.";
        }else if(order.busy()){
            result=order.poll(on()&&dealerui::open());
            if(result&&order.reached!=carma::Milestone::none){
                enqueue(order.reached,order.epoch);
                perf.note(order.reached==carma::Milestone::premium?"MarketV2 unlocked Premium":"MarketV2 halfway to Premium");
            }
        }
        else if(buyback.busy())result=buyback.poll();
        if(result){perf.note(result);refresh();info.status=result;}
        if(!busy()&&(result||elapsed>=readAt)){
            info.balance=balance();
            readAt=elapsed+.4;
        }
        info.busy=busy();
    }
};
Account account;
}
