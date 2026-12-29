#pragma once
#include <cstdint>
#include <optional>

// Supply the model's unmodified list price in whole dollars.
namespace pricing {
enum class Damage { unknown, clean, cosmetic, moderate, severe, disabled, totaled };
enum class Location { unknown, available, impound };
enum class Result { unresolved, pickup, insufficient, quoted, garageRequired };
enum class Shop { garage, station };
enum class Plan { standardOnly, discount };
enum class Member { premium=0, standard=1, locked=2, unknown=3 };
struct Quote {
    Result result;
    int64_t cash=0,repair=0,fee=0,delivery=0,savings=0;
};
// Version 1 has a single dollar tariff, including on previously upgraded saves.
constexpr bool canBuy(Member state,int balance,Plan plan=Plan::standardOnly){
    return plan==Plan::discount&&state==Member::standard&&balance>=12500;
}
inline std::optional<int> repairCost(Damage damage, int baseValue) {
    int rate,cap=INT32_MAX;
    switch (damage) {
        case Damage::clean: return 0;
        case Damage::cosmetic: rate=3; cap=5000; break;
        case Damage::moderate: rate=10; cap=40000; break;
        case Damage::severe: rate=40; cap=150000; break;
        case Damage::disabled: rate=60; cap=300000; break;
        case Damage::totaled: rate=75; break;
        default: return {};
    }
    if (baseValue<=0) return {};
    // A standard registration is estimated at a quarter of original value.
    // Apply the tier before rounding so one-off discounts and upgrades cannot
    // change the bill. Never use what this particular owner paid.
    auto amount=(int64_t(baseValue)*rate+200)/400;
    if (!amount) return {};
    return amount>cap?cap:int(amount);
}

inline Quote atShop(Shop shop,Damage damage,int baseValue,int balance,bool joey=false){
    if(balance<0||damage==Damage::unknown)return {};
    if(shop==Shop::station)
        return {Result::garageRequired};
    auto amount=repairCost(damage,baseValue);
    if(!amount)return {};
    const int due=joey?(*amount/2+*amount%2):*amount;
    return {due>balance?Result::insufficient:Result::quoted,due,due,0,0,*amount-due};
}

// Pass the current save's entitlement on every request. No credit counter
// participates in the price. Round line items so the receipt adds up.
inline Quote preview(Location location, Damage damage, int baseValue, int balance,
                     Member member, std::optional<int> delivery,Plan plan=Plan::standardOnly) {
    if (location==Location::impound) return {Result::pickup};
    if (location!=Location::available || balance<0 || !delivery || *delivery<0 ||
        (member!=Member::standard && member!=Member::premium)) return {Result::unresolved};
    auto repair=repairCost(damage,baseValue);
    if (!repair) return {Result::unresolved};
    int64_t fee=(int64_t(*repair)*20+50)/100;
    int64_t subtotal=*repair+fee+*delivery;
    int64_t savings=plan==Plan::discount&&member==Member::premium?(subtotal*15+50)/100:0;
    int64_t total=subtotal-savings;
    return {total>balance?Result::insufficient:Result::quoted,total,*repair,fee,*delivery,savings};
}

struct Offer {
    int clean,repair,amount;
    Damage condition;
    int deduction() const { return clean-amount; }
};
inline std::optional<Offer> trade(int clean,Damage condition,int stock) {
    if(clean<1||clean>100000000)return {};
    auto bill=repairCost(condition,stock);
    if(!bill)return {};
    int net=clean-*bill;
    if(condition!=Damage::clean&&net<250)net=250;
    if(condition==Damage::totaled)net=250;
    return Offer{clean,*bill,net,condition};
}
// Only stored damaged cars need the original damage deduction reversed.
// On Services the title can retain the pre-repair fee for several seconds
// after it has already restored the clean price in the menu.
inline std::optional<Offer> shopOffer(unsigned displayed,unsigned fee,Damage tier,int stock,bool stored) {
    if(!displayed||displayed>100000000)return {};
    if(stored&&tier!=Damage::clean){
        if(fee>100000000-displayed)return {};
        displayed+=fee;
    }
    return trade(int(displayed),tier,stock);
}
enum class Disposal { sale, scrap };
inline std::optional<int> proceeds(Disposal action, Location location, Damage damage,
                                   bool protectedCar, std::optional<int> saleOffer) {
    if (location!=Location::available || protectedCar || damage==Damage::unknown) return {};
    if (action==Disposal::scrap && damage==Damage::totaled) return 250;
    if (action==Disposal::sale && damage!=Damage::totaled && saleOffer && *saleOffer>0)
        return saleOffer;
    return {};
}
}
