#pragma once
enum Action:uintptr_t {None,Estimate};
std::atomic<uintptr_t> action{None};
void press(uintptr_t a,uint32_t){action.store(a);}
uint32_t recording,notices;
void show(const char* fmt,...){
    char line[256];
    va_list args;va_start(args,fmt);
    std::vsnprintf(line,sizeof line,fmt,args);
    va_end(args);
    perf.note(line);
    if(api->toast)api->toast(api->ctx,{reinterpret_cast<const uint8_t*>(line),std::strlen(line)},6500);
}
Car previous;
struct RecentCars {
    struct Entry {Car car;double time;};
    Entry rows[8]{};
    uint32_t owner=0;
    double nextRead=0;
    uint32_t lastSerial=0;
    void refresh(scooter::Identity id,bool trace){
        if(!id.valid()){lastSerial=0;return;}
        if(id.serial==lastSerial&&elapsed<nextRead)return;
        const bool first=id.serial!=lastSerial;
        const Car* prior=find(id);
        Car car;
        bool loaded=inspect(car,&id,prior?prior->car:Ref{});
        if(loaded)update(car);
        lastSerial=id.serial;nextRead=elapsed+.25;
        if(trace&&first){
            const Car* hit=find(id);
            char line[132];
            std::snprintf(line,sizeof line,"ConditionV1 record=%u source=%s tier=%s",id.serial,
                !hit?"unavailable":loaded&&hit->car==car.car?"live":"recent",hit?name(hit->tier):"unknown");
            perf.note(line);
        }
    }
    void update(const Car& v){
        if(v.owner!=owner){*this={};owner=v.owner;}
        Entry* oldest=&rows[0];
        for(auto& x:rows){
            if(x.car.car==v.car){oldest=&x;break;}
            if(!x.car.owner||x.time<oldest->time)oldest=&x;
        }
        *oldest={v,elapsed};
    }
    const Car* find(scooter::Identity id)const{
        const Car* hit=nullptr;
        for(const auto& x:rows){
            // Never price an owned car from an unregistered lookalike.
            // The full registration is checked again after the inventory scan.
            if(!x.car.linked()||x.car.model!=id.model||x.car.item!=id.variant||elapsed-x.time>300)continue;
            if(hit)return nullptr;
            hit=&x.car;
        }
        return hit;
    }
} recent;
double wait=0;
void live(Action a,double dt){
    auto& cfg=api->config;
    wait-=dt;
    if(wait>0&&a==None)return;
    wait=.5;
    Car now{};
    if(!inspect(now)){
        previous={};drivingPlate={};
        if(a==Estimate)show("Drive a car in free roam for an estimate.");
        return;
    }
    if(now.tier!=Damage::totaled)now.link=VehicleLink::inspectLink(now.car);
    recent.update(now);
    bool changed=!now.same(previous)||now.tier!=previous.tier||now.linked()!=previous.linked();
    if(cfg.get_bool(cfg.ctx,recording))drivingPlate.observe(now,changed);
    else drivingPlate={};
    if(changed){
        char line[200];
        std::snprintf(line,sizeof line,"VehicleV1 model=%016llx item=%08x stock=%d estimated=%d engine=%.4f body=%.4f tank=%.4f tier=%s owner_link=%d",
            (unsigned long long)now.model,now.item,now.value,int(now.estimated),now.engine,now.body,now.tank,name(now.tier),int(now.linked()));
        perf.note(line);previous=now;
    }
    if(a==Estimate||(changed&&!focus.bound()&&now.tier!=Damage::clean&&cfg.get_bool(cfg.ctx,notices))){
        const bool first=chapter::current()==chapter::first&&api->config.get_bool(api->config.ctx,physical);
        auto price=pricing::atShop(pricing::Shop::garage,now.tier,now.value,INT32_MAX,first);
        if(price.result==pricing::Result::quoted&&now.value){
            if(first){
                show("Joey | %s cash at half price",invoice::Dollars(price.cash).s);
                return;
            }
            auto q=pricing::preview(pricing::Location::available,now.tier,now.value,INT32_MAX,pricing::Member::standard,0);
            show("Garage | %s (%s)",invoice::Dollars(price.cash).s,name(now.tier));
            show("Scooter Bros | %s + delivery",invoice::Dollars(q.cash).s);
            if(now.estimated)show("Based on an estimated vehicle value.");
        }else show("No reliable base price available.");
    }
}
