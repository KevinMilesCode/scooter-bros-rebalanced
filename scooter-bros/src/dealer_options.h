#pragma once
#include <cstdint>
#include <iterator>
namespace dealer {
struct Finish { uint32_t item, rgb; const char* name; };
// Primary slot items and corresponding RGB values from the game's paint list.
// Some kits have their own palette. Recheck the exact vehicle before use.
constexpr Finish finishes[]={
    {0,0,"Dealer choice"},
    {0xcd483452,0x0d0d0d,"Jet black"},
    {0x7607d92b,0xe6e6e6,"Cloud white"},
    {0x7ae9878c,0xb2b2b7,"Sterling silver"},
    {0x28fca27b,0xbf0606,"Chili red"},
    {0xe3c925cd,0xe05707,"Tangerine"},
    {0x686a9b65,0xfdcb18,"Sunburst"},
    {0xcaca54a9,0x00999c,"Ocean teal"},
    {0xcbd40d20,0x0055c4,"Atlantic blue"},
    {0x770c1605,0x54285e,"Midnight plum"},
};

struct Breakdown { int vehicle,state,county; };
// Carma lists an all-in price. Back out tax in whole game dollars, keeping
// the rounding remainder in the state line. No second debit or repair markup.
constexpr Breakdown includedTax(int price){
    if(price<=0)return {};
    const int base=price<=5350?int((100LL*price+53)/107):int((100LL*(price-50)+53)/106);
    const int county=base<5000?(base+50)/100:50;
    return {base,price-base-county,county};
}
}
