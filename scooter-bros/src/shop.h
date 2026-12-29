#pragma once
// Independent station prompt guards. The garage has a separate checkout.
namespace shop {
constexpr uint32_t garageText=0x0a71c377,minorText=0xd9a9b57c;
// Separate mod-shop confirmation, distinct from free and VIN work.
constexpr uint32_t confirmText=0x2e685953,freeText=0xaa3e13a8;
constexpr uint32_t repair=0x598ef90a,tune=0xc0381474,gas=0xc791951b;
bool stationDisabled(){
    return physical&&!session::stale()&&api->config.get_bool(api->config.ctx,enabled)&&
        api->config.get_bool(api->config.ctx,physical);
}
constexpr U native[]={0xC353F42F8DF7CA46,0x2383CE86E9D52467,0x6A8A4B809BEC56D9,
    0x62CFE87AB90C8339,0xB2EC30A6FF121772,0xBF10F9E81F09A0F9,
    0xE2C0533AD878339E,0xFF799680DE19F1DC,0x1AA4540B8F029320,
    0x5244C93E0454924A};
constexpr unsigned count=sizeof native/sizeof *native;
U handles[count]{};
struct Context {
    Car car{};
    double last=0;
    unsigned signals=0,lastSignals=0;
    uint32_t prompt=0;
    bool supported()const{
        return car.owner&&elapsed>=last&&elapsed-last<30&&stationDisabled()&&
            car.tier!=Damage::unknown&&car.tier!=Damage::clean&&car.value>0;
    }
    void update(const Car& v){
        if(!car.same(v)||car.tier!=v.tier)signals=lastSignals=0;
        car=v;last=elapsed;
    }
    void denyStation(unsigned reason){signals|=8192u|reason;}
    void flush(){
        if(signals==lastSignals)return;
        if((signals&~lastSignals)&8192u)perf.note("StationV1 repair service denied fee=c0381474");
        if((signals&~lastSignals)&(64u|8u|128u))show("Station repairs unavailable. Visit a garage.");
        char msg[96];
        std::snprintf(msg,sizeof msg,"ShopV1 signals=%x condition=%s",signals,name(car.tier));
        perf.note(msg);lastSignals=signals;
    }
} state;
}
#include "garage.h"
namespace shop {
// The pump uses the same priced caption for fuel and repairs. Ask the
// game for the plain service name only when the first boxed argument
// identifies the disabled tune-up. Neither the price nor the fuel text
// is edited. A malformed argument list leaves the stock caption intact.
bool plainStationLabel(U hash,const U* a,U* out){
    constexpr uint32_t priceLabel=0x801c6bfa;
    if(!out||a[0]||a[1]!=priceLabel||!stationDisabled()||
       !api->natives.on_script_thread||!api->natives.on_script_thread()||
       !api->natives.invoke||!stockdb::region(a[2],56))return false;
    struct Arguments { U type; uint32_t count,capacity,stride,flags; U meta,element,key,price; } list{};
    static_assert(sizeof(list)==56);
    if(!readTitle(a[2],&list,sizeof list)||list.count!=2||list.capacity!=2||list.stride!=8||
       !stockdb::region(list.key,12)||!stockdb::region(list.price,12)||list.key==list.price)return false;
    uint32_t fee=0,amount=0;
    if(!readTitle(list.key+8,&fee,4)||fee!=tune||
       !readTitle(list.price+8,&amount,4)||!amount||amount>999999999)return false;
    // The literal service label has no price placeholder. The inner
    // call uses the direct label, so it cannot match priceLabel again.
    const auto text=invoke(hash,{0,tune,a[2]});
    if(!text.ok||!text.data.valid()||!text.data.a)return false;
    out[0]=text.data.a;
    state.denyStation(4);
    return true;
}
bool pre(uintptr_t index,U hash,const U* a,uint32_t n,U* out){
    if(index<28||index>=28+count||hash!=native[index-28]||!a||!n||session::stale())return false;
    unsigned op=unsigned(index-28);
    if(op<3){
        if(op==1&&n==3&&plainStationLabel(hash,a,out))return true;
        if(n>=2&&stationDisabled()&&(uint32_t(a[1])==minorText||uint32_t(a[1])==tune))state.denyStation(2);
        return false;
    }
    auto id=uint32_t(a[0]);
    // Same item availability predicate used by the VISE shop catalog.
    // Leave fuel alone. Block a stock garage purchase during our quote.
    if(op==9){
        if(n!=1||!out||!stationDisabled())return false;
        if(id==repair&&garage.guards()){out[0]=1;return true;}
        if(id!=tune)return false;
        state.denyStation(0xc00);
        out[0]=1;return true;
    }
    if(op==8){
        if(id&&state.supported())state.signals|=32;
        if(!id){garage.paidReceipt=0;garage.close();}
        return false;
    }
    if(!id||id==UINT32_MAX)return false;
    if(op==3&&n==2){
        if(state.prompt==id)state.prompt=0;
        if((uint32_t(a[1])==minorText||uint32_t(a[1])==tune)&&stationDisabled()){
            state.prompt=id;state.denyStation(64);
        }
        return false;
    }
    if(state.prompt!=id)return false;
    if(op==4){state.prompt=0;return false;}
    if(op>=5&&op<=7&&out&&stationDisabled()){
        state.denyStation(128);out[0]=0;return true;
    }
    return false;
}
}
