#pragma once
namespace scooter {
enum class Presentation { unknown, dollars, credits };
struct Request {
    Identity vehicle{};
    uint32_t base=0,distanceCharge=0,repair=0;
    Presentation layout=Presentation::unknown;
    // This describes what the current screen shows. It is never proof of an
    // entitlement, which must also work for a member with no remaining credits.
    bool known()const{return layout!=Presentation::unknown;}
    int delivery()const{return known()?int(base+distanceCharge):-1;}
    int original()const{return known()?delivery()+int(repair):-1;}
    bool same(const Request& x)const{
        return known()&&layout==x.layout&&vehicle.model==x.vehicle.model&&
            vehicle.serial==x.vehicle.serial&&vehicle.variant==x.vehicle.variant&&
            vehicle.saveKey==x.vehicle.saveKey&&base==x.base&&distanceCharge==x.distanceCharge&&repair==x.repair;
    }
    pricing::Quote quote(pricing::Location where,pricing::Damage tier,int listPrice,
                         int balance,pricing::Member member)const{
        if(!known()||!vehicle.valid()||member==pricing::Member::unknown||
           layout!=Presentation::dollars)return {};
        if(where==pricing::Location::available&&((tier==pricing::Damage::clean)!=(repair==0)))return {};
        return pricing::preview(where,tier,listPrice,balance,member,delivery());
    }
};
template<class Screen>Request readRequest(const Screen& screen){
    if(!screen.onService()||!screen.identity().valid())return {};
    auto word=[&](unsigned offset){return screen.field(offset/4);};
    // Observed clean and damaged standard requests. Reject other action types
    // until the native repair-only, retrieval and heat paths are identified.
    if(word(0x15c)!=100||word(0x160)!=125||word(0x164)!=450||word(0x168)!=12500||
       word(0x16c)!=100||!requestAllowed(word(0x114),word(0x130),word(0x158)))return {};
    const auto repair=word(0x120),distance=word(0x128);
    if(repair!=word(0xfc)||repair!=word(0x150)||repair>100000000||distance>1000000)return {};
    auto credits=word(0x144),offer=word(0x14c);
    if(credits>1||offer>1||credits==offer)return {};
    return {screen.identity(),word(0x15c),distance,repair,credits?Presentation::credits:Presentation::dollars};
}
}
