#pragma once
namespace dealer {
struct Restoration {uint32_t base,preset;};
// The registered vehicle's own original edition (setup word 12), never its
// current paint, nickname, mod kit or the player's global quest progress.
// Garage Lens preset identifiers, with this build's VISE registration items.
constexpr Restoration restored[]={
    {0xb52a3f73,0xcad4df57}, // Axanthic Transgressor
    {0x89218095,0x0459c52d}, // Survivor Riata
    {0x629d02cc,0x9703cc21}, // Endurance Mamba GT
    {0x7ba67316,0x59445280}, // Revival Kit Car
    {0x4135760f,0x312a6ab5}, // Born Free Deviant
};
template<class Vehicle> bool restoration(const Vehicle& car){
    if(!car.inventory||!car.row.guid.valid()||!car.row.parent.valid()||
       !car.setup.serial()||car.setup.serial()==UINT32_MAX||
       !car.setup.key()||car.setup.key()==UINT32_MAX||car.setup.key()==car.setup.serial())return false;
    for(auto reward:restored)
        if(reward.base==car.row.item&&reward.preset==car.setup.preset())return true;
    return false;
}
}
