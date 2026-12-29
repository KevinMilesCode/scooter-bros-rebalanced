#pragma once
#include <cstdint>
namespace carma {
constexpr uint64_t threshold=1000000;
constexpr int discount=15;
enum class Milestone { none, halfway, premium };
constexpr Milestone crossed(uint64_t before,uint64_t after){
    if(before<threshold&&after>=threshold)return Milestone::premium;
    if(before<threshold/2&&after>=threshold/2)return Milestone::halfway;
    return Milestone::none;
}
constexpr const char* message(Milestone level){
    return level==Milestone::premium?"Carma Premium unlocked. Both drivers get 15% off and access to two rare cars.":
           level==Milestone::halfway?"Carma purchases reached $500,000. You're halfway to Premium!":nullptr;
}
struct History {
    uint64_t spend=0;
    bool premium()const{return spend>=threshold;}
    uint32_t remaining()const{return premium()?0:uint32_t(threshold-spend);}
    void purchased(uint32_t paid){spend+=paid;}
};
static_assert(sizeof(History)==8);
}
