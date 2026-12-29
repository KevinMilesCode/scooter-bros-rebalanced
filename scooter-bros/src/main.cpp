#include <chrono>
#include <iterator>
#include "scooter_focus.h"
#include "stored.h"
#include "performance.h"
#include "version.h"

#include "bank.h"
#include "quote.h"
#include "request.h"
#include "invoice.h"
#include "portraits.h"
#include "stock.h"
#include "registration.h"
#include <cstdarg>
#include <initializer_list>
namespace {
const pengvin_host_api_t* api=nullptr;
uint32_t enabled=0, interval=0;
double remaining=0;

scooter::Focus focus;
scooter::Identity last{};
bool lastService=false, unavailable=false;
double elapsed=0;

bool readTitle(uintptr_t,void*,size_t) noexcept;
#include "session.h"
#include "vehicle.h"
#include "chapter.h"
#include "plate.h"
uint32_t physical=0;
#include "service.h"
#include "menu.h"
#include "owned_reader.h"
#include "repair_panel.h"
#include "shop.h"
#include "shop_row.h"
#include "words.h"
#include "purchase.h"
#include "garage_list.h"
#include "handset.h"
#include "delivery.h"
#include "joey.h"
#include "membership.h"
#include "checkout.h"
#include "registration_shop.h"
#include "route.h"
#include "schema.h"
#include "phone.h"
nicknames::Name serviceName(scooter::Identity id){
    const auto& lookup=rate.ownership.search;
    return rate.matches(id)&&lookup.unique()&&lookup.result.matches(id)?vehicleName(&lookup.result):nicknames::Name{};
}
#include "registry.h"
#include "scrap.h"
#include "resale.h"
namespace dealer {void observeGrant(uintptr_t,U,const U*,uint32_t,const U*);}
#include "watch.h"
#include "receipt.h"
#include "dealer_catalog.h"
#include "dealer_native.h"
#include "dealer_exceptions.h"
#include "dealer_rewards.h"
#include "dealer_order.h"
// VISE owns the objective slot and refuses when a story objective is in it.
// Queue once from the confirmed wanted transition for the next script callback.
bool alertPending=false;
void plateNotice(){alertPending=true;}
bool objectiveNotice(const char* reason){
    auto* h=bank::bridge.load();
    vise_native_ctx_v1 data{};
    data.size=sizeof data;data.arg_count=2;
    data.args[0]=U(reason);data.args[1]=6000;
    return h&&h->invoke_native(h->ctx,0x564953454F424A31ULL,&data)==VISE_OK&&
       data.return_count&&data.returns[0];
}
void explainPlate(){
    if(!alertPending)return;
    alertPending=false;
    if(session::stale()||!freeRoam())return;
    static constexpr char reason[]="Police flagged your street-registered plate.";
    if(objectiveNotice(reason))perf.note("PatrolV2 plate objective displayed");
    else show("%s",reason);
}
#include "patrol.h"
#include "patrol_driver.h"
#include "market.h"

struct CaptureState {
    double until=0,next=0;
    uint32_t page=0;
    uint32_t routePage=0,recordId=0,code1=0,code2=0,code3=0;
    unsigned observations=0;
    void availability(){
        if(!until||elapsed>=until||observations>=48||!focus.identity().valid())return;
        const auto a=focus.field(0x114/4),b=focus.field(0x130/4),c=focus.onService()?focus.field(0x158/4):0;
        if(routePage==focus.page()&&recordId==focus.identity().serial&&a==code1&&b==code2&&c==code3)return;
        routePage=focus.page();recordId=focus.identity().serial;code1=a;code2=b;code3=c;++observations;
        // The first value is the section, not a refusal. Keep the two
        // independent native restrictions intact on both supported sections.
        char line[144];
        std::snprintf(line,sizeof line,"AvailabilityV1 page=%s record=%u codes=%u/%u/%u",
            focus.onService()?"service":"list",recordId,std::min(a,256u),std::min(b,256u),std::min(c,256u));
        perf.note(line);
    }
    unsigned lines=0;
    char previous[1200]{};
    void record(uint32_t frame){
        if(!until)return;
        if(elapsed>=until||lines>=48){
            until=0;return;
        }
        if(elapsed<next||!focus.page())return;
        next=elapsed+.25;
        char fields[1200]{};
        size_t used=0;
        for(unsigned i=4;i<96;++i){
            if(i==48||i==49||i==52||i==58||i==59||i==64||i==65||i==69||i==70)continue;
            auto v=focus.field(i);
            if(!v||v>50000000)continue;
            int n=std::snprintf(fields+used,sizeof fields-used," %03x=%u",i*4,v);
            if(n<=0||size_t(n)>=sizeof fields-used)break;
            used+=size_t(n);
        }
        if(lines&&page==focus.page()&&std::strcmp(previous,fields)==0)return;
        page=focus.page();
        std::memcpy(previous,fields,sizeof fields);
        char msg[1320];
        std::snprintf(msg,sizeof msg,"PremiumV1 sample=%u frame=%u page=%08x candidates%s",++lines,frame,page,fields);
        perf.note(msg);
    }
} capture;

void reset() noexcept {
    alertPending=false;
    dealer::resetGrants();patrol::reset();patrol::resetDriver();market::account.reset();
    if(salesLive)saleWatches(false,true);
    garageList::opening.clear();
    salvage::counter={};
    resale::shopPanel={};
    repairPanel::panel.release();
    joey::reset();
    membership::refund.pending=false;
    registry::app.reset();shop::row::menu={};shop::state={};shop::garage={};handset.stop();checkout={};delivery::reset();garageList::list={};recent={};
    tracking=false;
    reportAt=0;wait=0;previous={};drivingPlate={};
    action=None;capture={};rate={};events={};receipt={};schema={};
    standardFee::state.restore();
    if(!standardFee::state.pending)standardFee::state={};
    route::gate={};purchase::pending=0;purchase::used=purchase::reported=0;purchase::restart=0;purchase::rejected=false;
    remaining=elapsed=0;
    focus.reset();
    last={};
    unavailable=false;
}

bool readTitle(uintptr_t address, void* dst, size_t size) noexcept {
    ++perf.calls;
    return api->memory.read(address,static_cast<uint8_t*>(dst),size);
}

void sample(uint32_t frame,bool trace) noexcept {
    perf.activity |= Perf::Sample;
    scooter::Arena heap{};
    if (!readTitle(api->title_base+0xabce178,&heap.base,sizeof(heap.base)) ||
        !readTitle(api->title_base+0xabce1b0,&heap.size,sizeof(heap.size)) || !heap.valid()) {
        if (!unavailable) perf.note("FocusV1 heap unavailable");
        handset.stop();checkout={};unavailable=true;
        focus.reset();
        events={};rate={};
        capture={};
        last={};
        return;
    }
    unavailable=false;
    perf.activity |= focus.bound()?Perf::Observe:Perf::Scan;
    focus.poll(heap,readTitle,elapsed,route::gate.phase==1||elapsed<garageList::list.captureUntil||
        (garageList::opening.made>=2&&garageList::opening.fresh()));
    if(!focus.bound()){
        handset.stop();
        if(elapsed>=garageList::list.captureUntil||garageList::list.count)garageList::list={};
    }else if(useApp()){
        handset.start();

    }
    if(handset.renaming&&!handset.namePageSeen&&focus.page()==0xe73ebaec){
        handset.namePageSeen=true;
        // Re-read the roster on return even if Rename was canceled. Never
        // infer the chosen name from the highlighted words in the picker.
        garageList::list.refreshBadges();
        rate={};
    }
    if(checkout.address){
        const bool namePage=handset.renaming==checkout.id.serial&&
            focus.editingName(checkout.id,checkout.address);
        if(!focus.bound()||(!namePage&&focus.identity().serial!=checkout.id.serial))checkout={};
        else if(namePage){checkout.selected=elapsed;checkout.ready=false;}
        else if(focus.page()==0xb05c3242&&(checkout.observed||elapsed-checkout.selected>2))checkout.restore();
    }
    if(trace&&focus.page()){
        if(!events.page&&!capture.until){
            capture={};capture.until=elapsed+45;
        }
        if(!focus.onService()||focus.identity().serial!=events.serial)schema={};
        schema.observe();
        events.page=focus.page();
        events.serial=focus.identity().serial;
    }else{
        events={};
        capture={};
    }
    if(trace)capture.availability();
    capture.record(frame);

    auto id=focus.identity();
    bool service=focus.onService();
    recent.refresh(id,trace);
    if(service&&id.valid()&&(trace||checkout.address||(handset.handle&&useApp()&&focus.field(0x15c/4)==100))){
        rate.update(id,trace);
        if(checkout.address&&!checkout.confirmed){
            const auto& scan=rate.ownership.search;
            checkout.impounded=scan.unique()&&scan.result.site==fleet::Site::impound;
            const bool clean=!checkout.original;
            if(clean&&scan.unique()&&!checkout.driver)checkout.driver=scan.owner;
            bool ready=scan.unique()&&scan.roster.ready()&&scan.owner==checkout.driver&&
                scan.ticket.valid(id)&&(clean?!scan.result.setup.repair():checkout.labor>0)&&rate.request.known()&&
                rate.request.layout==scooter::Presentation::dollars&&
                rate.request.repair==checkout.fare()&&rate.request.distanceCharge==checkout.distance;
            const auto* measured=recent.find(id);
            if(ready&&!clean&&(!measured||!measured->link.matches(scan.owner,scan.result.row.guid.words)))ready=false;
            checkout.ready=ready;
            if(ready)checkout.ticket=scan.ticket;
            checkout.registration=ready?scan.result.row.guid:fleet::Guid{};

        }
    }
    else if(rate.id.valid())rate={};
    if(handset.handle&&useApp()&&focus.listPage()){
        if((!checkout.address||!handset.painted)&&!membership::refund.render())handset.selection(id);
    }else if(handset.handle&&useApp()&&focus.servicePage()){
        const auto* hit=id.valid()?recent.find(id):nullptr;
        const bool measured=hit&&hit->owner==checkout.driver&&hit->tier==checkout.tier;
        auto& lookup=rate.ownership.search;
        if(rate.matches(id)&&lookup.unique()&&lookup.result.site==fleet::Site::impound){
            handset.display(id.serial,{catalog(id.model)->title,"Collect this car at the impound lot.",0,0,0,0,invoice::invalid,false});
        }else if(!id.valid()||!checkout.address||!checkout.present(rate.request,measured))handset.unavailable(id);
    }else if(handset.painted)handset.hide();
    if (!id.valid()) {
        if (last.valid()) perf.note("FocusV1 selection unavailable");
        last={};
        return;
    }
    if (last.model==id.model && last.serial==id.serial && last.variant==id.variant &&
        last.saveKey==id.saveKey && lastService==service) return;
    char line[192];
    std::snprintf(line,sizeof line,
        "FocusV1 frame=%u page=%s model=%016llx record=%u variant=%u key=%u",
        frame,service?"service":"list",static_cast<unsigned long long>(id.model),
        id.serial,id.variant,id.saveKey);
    perf.note(line);
    last=id;
    lastService=service;
}

void tick(uintptr_t, uint32_t frame, double dt, bool ready) noexcept {
    if(!api->natives.on_script_thread())return;
    standardFee::state.restore();
    if(!ready||!std::isfinite(dt)||dt<=0||dt>1.){
        if(!ready)handset.hide();
        if(market::available)patrol::drive(0,0,dt);
        shop::garage.close();
        // A paused phone may survive an interrupted tick. Retain its order
        // guard until a fresh sample, a real save transition or an exit.
        if(session::stale())reset();
        else{receipt={};previous={};action=None;}
        return;
    }
    if (!api->config.get_bool(api->config.ctx, enabled)) {
        if(market::available)dealerui::tick(market::account.info,false);
        checkout.restore();
        if (perf.enabled) { perf.flush(true); perf.enabled=false; }
        reset();
        return;
    }
    if(session::stale()){
        session::applied=session::epoch.load();
        reset();
    }
    perf.begin();
    elapsed+=dt;
    saleWatches(api->config.get_bool(api->config.ctx,conditionSales));
    if(!tracking.exchange(true)){
        char info[96];
        std::snprintf(info,sizeof info,"SetupV1 vise=%d registered_watches=%d%d%d%d%d%d",
            bank::bridge.load()!=nullptr,!!handles[0],!!handles[1],!!handles[2],!!handles[3],!!handles[4],!!handles[5]);
        perf.note(info);
        perf.note(salesLive?"SaleV2 supported shop menus only":"SaleV2 game prices, no sale watches");
        unsigned guards=0,probes=0;
        for(auto slot:purchase::handles)guards+=!!slot;
        for(auto slot:route::handles)probes+=!!slot;
        std::snprintf(info,sizeof info,"SetupV2 fee_hooks=%u/%u query_hooks=%u/%u save_boundary=%d",
            guards,purchase::count,probes,unsigned(route::Count),!!session::handle);
        perf.note(info);
        unsigned installed=0;
        for(auto slot:shop::handles)installed+=!!slot;
        std::snprintf(info,sizeof info,"SetupV3 physical=%u/%u phone_target=%d",installed,shop::count,!!api->screens.watch);
        perf.note(info);
    }
    if(!useApp()){
        joey::reset();
        if(checkout.address)checkout.restore();
        if(handset.handle)handset.stop();
        delivery::reset();garageList::list={};garageList::opening.clear();receipt={};purchase::rejected=false;
    }else {membership::refund.scan();delivery::tick();joey::tick();checkout.sample();checkout.controls();}
    standardFee::state.tick();
    report(frame);
    const bool trace=api->config.get_bool(api->config.ctx,recording);
    purchase::flush(trace);
    route::gate.enabled=trace;
    if(trace){
        route::gate.flush();
        if(events.pending&&events.page==0x3d4d7e7b)receipt.select(events.serial,events.parameter);
        events.flush(frame);
    }
    else{
        receipt={};events={};route::gate={};
        capture={};
    }
    perf.activity|=Perf::Observe;
    const auto command=Action(action.exchange(None));
    live(command,dt);
    if(api->config.get_bool(api->config.ctx,physical)){
        if(previous.owner)shop::state.update(previous);
        shop::state.flush();shop::garage.tick(dt);
    }else {shop::row::menu={};shop::state={};shop::garage={};}
    if(salesLive){
        salvage::counter.tick();
        resale::shopPanel.tick();
    }
    registry::app.tick();
    market::account.tick();
    auto& config=api->config;
    if(market::checks&&market::chance&&market::available){
        auto mode=config.get_choice(config.ctx,market::checks);
        patrol::drive(mode,std::clamp<int64_t>(config.get_int(config.ctx,market::chance),0,100),dt);
    }
    auto& list=garageList::list;
    if(list.open&&useApp()&&(focus.listPage()||(!list.count&&elapsed<list.captureUntil))){
        // Trunk and ownership badges used to wait for each 50ms UI sample.
        // Spend one bounded slice per frame, including the opening animation.
        portraits::cache.warm();
        if(!list.announced&&focus.bound()&&focus.listPage()&&focus.identity().valid()&&catalog(focus.identity().model)){
            list.pollBadges();
            if(list.badges.roster.ready()&&list.inspected>=list.badges.roster.size){
                list.announced=true;remaining=0;
                char line[108];
                std::snprintf(line,sizeof line,"GarageListV4 badges=%u elapsed_ms=%.0f",list.inspected,1000*(elapsed-list.began));
                perf.note(line);
            }
        }
    }
    if(handset.painted&&handset.previous.state==invoice::picker&&garageList::list.fast())remaining=0;
    remaining-=dt;
    if (remaining<=0) {
        sample(frame,trace);
        remaining=focus.bound()?.05:std::clamp<int64_t>(api->config.get_int(api->config.ctx, interval),50,5000)*0.001;
    }
    perf.end(frame,dt);
}
void shutdown(uintptr_t user) noexcept {
    tracking=false;
    if(market::available){dealerui::shutdown();market::available=false;}
    if(api->natives.on_script_thread())checkout.restore();
    dealer::watchGrants(false);watches(false);portraits::cache.stop();
    registry::app.reset();session::stop();
    report(0,true);
    bank::stop(nullptr);
    stopPerf(user);
    reset();
}
}

void bank::dispatch(void*,double){
    if(!bridge.load()||!api->natives.on_script_thread())return;
    inDispatch=true;
    bool active=tracking&&!session::stale()&&api->config.get_bool(api->config.ctx,enabled);
    words::sync(active);
    membership::refund.settle(active&&useApp());
    if(active&&useApp()){
        checkout.refreshCash();delivery::handoff.money();
        if(focus.bound()&&labels.resolve(bank::textLabel))remaining=0;
    }
    if(active)registry::app.bankTick();
    if(active)market::account.settle();
    if(active)explainPlate();
    if(active&&shop::stationDisabled())shop::garage.settle();
    if(active&&api->config.get_bool(api->config.ctx,recording)){
        if(useApp())receipt.observe();else receipt={};

    }else receipt={};
    inDispatch=false;
}

extern "C" __attribute__((visibility("default")))
bool pengvin_mod_entry(const pengvin_host_api_t* h, pengvin_mod_callbacks_t* cb) noexcept {
    if (!h || !cb || h->abi_version!=PENGVIN_MOD_ABI_VERSION ||
        h->size<sizeof(*h) || cb->size<sizeof(*cb) || h->title_timestamp!=1794606036 ||
        !h->memory.read || !h->title_base || h->title_image_size<0xabce1b8 ||
        !h->natives.invoke || !h->natives.on_script_thread || !h->log || !h->config.register_bool ||
        !h->config.register_int || !h->config.get_bool || !h->config.get_int) return false;
    api=h;
    auto& cfg=h->config;
    enabled=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("enabled"),PENGVIN_UTF8_LIT("Enabled"),
        PENGVIN_UTF8_LIT("Enable vehicle repair pricing and service changes."),true,nullptr,0);
    interval=cfg.register_int(cfg.ctx,PENGVIN_UTF8_LIT("sample_ms"),PENGVIN_UTF8_LIT("Check interval (ms)"),
        PENGVIN_UTF8_LIT("Phone sampling interval. Driving estimates update twice per second."),50,50,5000,50,nullptr,0);
    if (!enabled || !interval || !registerControls() || !perf.install(h)) return false;
    // Resolve fonts once during load. In 0.10.0 the very first Request
    // paid for Cairo's setup on the script thread (13.46 ms).
    if(h->screens.paint&&h->screens.watch){
        invoice::Canvas warm;
        warm.render(handset.pixels,{"","",100,0,0,0,invoice::checking,true});
    }
    portraits::cache.start(h->title_dir);
    bank::attach(h);
    session::install();
    handset.serviceVehicle=+[](scooter::Identity id)->const fleet::Vehicle* {
        const auto& lookup=rate.ownership.search;
        return rate.matches(id)&&lookup.unique()&&lookup.result.matches(id)?&lookup.result:nullptr;
    };
    market::install();
    if(market::available)cb->overlay=dealerui::overlay;
    dealer::watchGrants(true);
    watches(true);
    cb->tick=tick;
    cb->shutdown=shutdown;
    h->log(h->ctx,PENGVIN_LOG_INFO,PENGVIN_UTF8_LIT(MOD_LABEL " ready. Carma, Joey, garage payments and Scooter Bros."));
    return true;
}
