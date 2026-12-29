#pragma once
#include <cstdint>
#include <cstddef>

// Title 1.0.2.1, item shop index used by _ITEMDATABASE_GET_ITEM_SHOP_COST.
// Select only the base spec's single-dollar BUY component. Zero means no price.
// A spec-to-model hash, registration amount or sale offer is never a dollar input.
namespace stockdb {
using Ptr=uintptr_t;
using Id=uint32_t;
constexpr Ptr indexRva=0xabb9aa8;
constexpr Id buy=0xc96fec6b, registration=0xf84593a4, dollar=0x7c407083, type=0x537ee473;
struct Item { Id key; Id reserved[5]; Ptr costs; uint16_t count; uint16_t extra[3]; };
struct Cost { Id kind,units,category,pad; Ptr parts; uint16_t count,capacity; Id extra[5]; };
struct Part { Id currency,amount; };
static_assert(sizeof(Item)==40&&offsetof(Item,costs)==24&&offsetof(Item,count)==32);
static_assert(sizeof(Cost)==48&&offsetof(Cost,parts)==16&&offsetof(Cost,count)==24);
static_assert(sizeof(Part)==8);
inline bool region(Ptr p,size_t n){
    return p>=65536&&!(p&7)&&p<=UINTPTR_MAX-n;
}
template<class Read> int listPrice(Ptr image,Id spec,Read read,int estimate=0,bool* estimated=nullptr,bool unitFee=false,Id kind=buy,Ptr* amountAddress=nullptr){
    if(amountAddress)*amountAddress=0;
    if(estimated)*estimated=false;
    Ptr shop=0,rows=0;
    uint16_t count=0;
    if(!spec||!region(image,indexRva+8)||!read(image+indexRva,&shop,8)||!region(shop,64)||
       !read(shop+48,&rows,8)||!read(shop+56,&count,2)||!count||!region(rows,count*sizeof(Item)))return 0;
    unsigned lo=0,hi=count;
    while(lo<hi){
        unsigned mid=lo+(hi-lo)/2;
        Id key=0;
        if(!read(rows+sizeof(Item)*mid,&key,sizeof key))return 0;
        if(key<spec)lo=mid+1;else hi=mid;
    }
    Item item{};
    if(lo<count&&!read(rows+lo*sizeof(Item),&item,sizeof item))return 0;
    if(lo>=count||item.key!=spec){
        if(!estimate)return 0;
        Ptr check=0;
        if(!read(image+indexRva,&check,8)||check!=shop||!read(shop+48,&check,8)||check!=rows)return 0;
        if(estimated)*estimated=true;
        return estimate;
    }
    if(
       !item.count||item.count>16||!region(item.costs,item.count*sizeof(Cost)))return 0;
    Cost costs[16]{};
    if(!read(item.costs,costs,item.count*sizeof(Cost)))return 0;
    int price=0;Ptr location=0;
    for(unsigned i=0;i<item.count;i++){
        const auto& c=costs[i];
        if(c.kind!=kind)continue;
        Part part{};
        if(price||c.units!=1||c.category!=type||c.count!=1||c.capacity!=1||
           !region(c.parts,sizeof part)||!read(c.parts,&part,sizeof part)||
           part.currency!=dollar||part.amount<(unitFee?1u:100u)||part.amount>100000000)return 0;
        price=int(part.amount);location=c.parts+offsetof(Part,amount);
    }
    Ptr check=0;
    if(!price||!read(image+indexRva,&check,8)||check!=shop||!read(shop+48,&check,8)||check!=rows)return 0;
    if(amountAddress)*amountAddress=location;
    return price;
}
}
