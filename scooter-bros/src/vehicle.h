#pragma once
using pricing::Damage;
using U=uint64_t;
#include "catalog.h"
struct Ref {
    U a=0,b=0;
    bool operator==(Ref x)const{return a==x.a&&b==x.b;}
    bool valid()const{return (a||b)&&a!=UINT64_MAX;}
};
struct Answer {
    Ref data{};
    bool ok=false;
    bool yes()const{return ok&&(data.a&255);}
    bool no()const{return ok&&!(data.a&255);}
    float fraction()const{
        float x;
        std::memcpy(&x,&data.a,4);
        return ok&&std::isfinite(x)&&x>=0&&x<=1.001f?x:-1;
    }
};
Answer invoke(U hash,std::initializer_list<U> args={}){
    alignas(16) U result[2]{};
    ++perf.calls;
    if(!api->natives.invoke(hash,args.begin(),args.size(),result,2))return {};
    return {{result[0],result[1]},true};
}
Answer get(U id,Ref e){return invoke(id,{e.a,e.b});}
constexpr U modelKeyId=0xA81D93C14400F82A, fixedId=0x562E51A9867EED7D;
constexpr U removeId=0x3785B81DE362C478,partId=0x39BF898F1305D8F6;
#include "vehicle_link.h"
struct Car {
    VehicleLink link{};
    Ref ped{},car{};
    U model=0;
    uint32_t item=0,owner=0;
    int value=0;
    bool estimated=false,drivable=false;
    float engine=0,body=0,tank=0;
    Damage tier=Damage::unknown;
    bool linked()const{
        return link.known()&&link.inventory==owner&&link.kind==0x80000000u;
    }
    bool same(const Car& o)const{
        return ped==o.ped&&car==o.car&&owner==o.owner&&model==o.model&&item==o.item&&value==o.value&&estimated==o.estimated;
    }
};
constexpr const char* names[]={"unknown","clean","minor","moderate","severe","disabled","totaled"};
const char* name(Damage t){return names[unsigned(t)];}
Damage classify(float health,bool dead,bool driveable,bool puncture){
    if(health<0||!std::isfinite(health)||health>1.001f)return Damage::unknown;
    if(dead&&health<0.25f)return Damage::totaled;
    if(dead)return Damage::unknown;
    if(!driveable&&health<0.4f)return Damage::disabled;
    if(health<0.5f)return Damage::severe;
    if(health<0.85f)return Damage::moderate;
    if(health<0.999f||puncture)return Damage::cosmetic;
    return Damage::clean;
}
bool freeRoam(){
    uint8_t mission=1,activity=1;
    if(!readTitle(api->title_base+0x098F84A8,&mission,1)||mission||
       !readTitle(api->title_base+0x09E40E38,&activity,1)||activity||
       !invoke(0x6F9A64F38E2B40A7).no()||!invoke(0xAD6886E212DF34E0).no()||
       !invoke(0x5729033625EDA6F2).no())return false;
    return true;
}
bool inspect(Car& s,const scooter::Identity* selected=nullptr,Ref known={}){
    // Only the optional driving estimates are limited to free roam.
    if(!selected&&!freeRoam())return false;
    if(selected&&!catalog(selected->model))return false;
    auto p=invoke(0x6471F11FF69D8A77).data;
    if(!p.valid()||!get(0xD1F0E9882BD42914,p).yes()||!get(0x18AFB44582A4E077,p).no())return false;
    // GET_PLAYERS_LAST_VEHICLE returns a two-word handle. Query on
    // the script tick, outside any UI event or native watch callback.
    auto v=selected?(known.valid()?known:invoke(0xF4F4E615D069188D).data):
                    invoke(0xE5D157829F6B52FE,{p.a,p.b,0}).data;
    if(!v.valid()||!get(0xD1F0E9882BD42914,v).yes())return false;
    if(!selected&&!(invoke(0x8F49AC9944BF22DD,{v.a,v.b,UINT32_MAX}).data==p))return false;
    s.ped=p;s.car=v;
    s.owner=uint32_t(get(0x5C09919CEC2DCB5D,p).data.a);
    s.model=get(0x6DEF2C9A2589560C,v).data.a;
    s.item=uint32_t(get(0xDE8970004F3DF5DE,v).data.a);
    if(!s.owner||s.owner==UINT32_MAX||!s.model||s.model==UINT64_MAX)return false;
    if(selected&&(selected->model!=s.model||selected->variant!=s.item))return false;
    auto* base=catalog(s.model);
    if(base)s.value=stockdb::listPrice(api->title_base,base->spec,readTitle,base->estimate,&s.estimated);
    s.body=get(0x81CC3E91BDEEC47A,v).fraction();
    s.engine=get(0xBC4DDF7E6F240053,v).fraction();
    s.tank=get(0x92AF6741E1A564CA,v).fraction();
    auto dead=get(0x18AFB44582A4E077,v);
    auto drive=invoke(0xF09D8C864792D64E,{v.a,v.b,0,0});
    if(!dead.ok||!drive.ok)return false;
    s.drivable=drive.yes()&&dead.no();
    bool tyre=false;
    float health=std::min({s.engine,s.body,s.tank});
    if(health>=.999f)for(U i=0;i<8;++i){
        auto burst=invoke(0x0522993D57192214,{v.a,v.b,i,0});
        if(!burst.ok)return false;
        if(burst.yes()){tyre=true;break;}
    }
    s.tier=classify(health,dead.yes(),drive.yes(),tyre);
    if(selected||s.tier==Damage::totaled)s.link=VehicleLink::inspectLink(v);
    return s.tier!=Damage::unknown;
}
