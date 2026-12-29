#pragma once
#include "stock.h"
#include <algorithm>

// Private story registration. Never infer a registration from a sale,
// repair, character's saved price, or an estimated vehicle value.
namespace registration {
using Id=uint32_t;
using Ptr=uintptr_t;
struct Edition { Id item,kit,base; };
constexpr Edition editions[]={
#include "editions.inc"
};
constexpr bool sorted(){
    for(size_t i=0;i<sizeof(editions)/sizeof(*editions);++i){
        auto e=editions[i];
        if(!e.item||!e.kit||!e.base||e.item==e.base||(i&&editions[i-1].item>=e.item))return false;
    }
    return true;
}
static_assert(sorted());
inline const Edition* find(Id item){
    auto end=editions+sizeof(editions)/sizeof(*editions);
    auto it=std::lower_bound(editions,end,item,[](const Edition& e,Id k){return e.item<k;});
    return it!=end&&it->item==item?it:nullptr;
}

struct Price {
    const Edition* edition=nullptr;
    Id original=0,standard=0;
    Ptr component=0;
    explicit operator bool()const{return edition&&original&&original<standard&&standard<=100000000;}
};
template<class Read> Price resolve(Ptr image,const Edition* e,Read read){
    if(!e)return {};
    int fee=stockdb::listPrice(image,e->base,read,0,nullptr,true,stockdb::registration);
    if(!fee)return {};
    Ptr component=0;
    int orig=stockdb::listPrice(image,e->item,read,0,nullptr,true,stockdb::buy,&component);
    if(!orig||orig>=fee)return {};
    return {e,Id(orig),Id(fee),component};
}
// Validate one transient, managed BUY row. Use a pointer to the dollar
// amount in the result, never the address in the stock index.
struct Cost { Id kind,units,category,pad; Ptr parts,other; };
struct Array { Ptr type; Id count,capacity,stride,flags; Ptr reserved,element; };
static_assert(sizeof(Cost)==32&&sizeof(Array)==40);
template<class T,class Read> bool get(Ptr p,T& v,Read read){
    return stockdb::region(p,sizeof(T))&&read(p,&v,sizeof v);
}
template<class Read> Ptr amount(Ptr image,Ptr row,const Price& fee,Read read){
    Cost c{};
    Array a{};
    stockdb::Part part{};uint64_t name=0;
    if(!fee||!get(row,c,read)||c.kind!=stockdb::buy||c.category!=stockdb::type||
       c.units!=1||c.pad||!get(c.parts,a,read)||a.type!=image+0xabc4750||
       a.count!=1||a.capacity!=1||a.stride!=8||a.flags||a.reserved!=0x41||
       !stockdb::region(a.element,24)||!read(a.element+16,&name,8)||name!=0xa931dda3c66227dcULL||
       !get(c.parts+sizeof a,part,read)||
       part.currency!=stockdb::dollar||part.amount!=fee.original||c.parts+sizeof a+4==fee.component)return 0;
    return c.parts+sizeof a+4;
}
}

namespace registration {
constexpr Id included=0x82f1e033;
// A paid edition uses a single BUY attachment on a base grant. A free
// scripted grant has no such attachment. Reject mixed and ambiguous carts.
struct Order {
    Ptr type;
    Id kind,source,flags,base,units,charge;
    Ptr reserved[5],attachments;
};
struct Attachment { Ptr type; Id sku,units,slot,pad[3],charge,flags; };
static_assert(offsetof(Order,charge)==28&&offsetof(Order,attachments)==72);
static_assert(offsetof(Attachment,charge)==32);
template<class Read> Ptr paidRow(Ptr image,Ptr request,const Price& price,Read read){
    Order order{};
    Array list{};
    // The runtime can rebase the managed type descriptors independently.
    // Check the commit type name, then each row against its own array.
    uint64_t name=0;
    if(!price||!get(request,order,read)||!stockdb::region(order.type,24)||
       !read(order.type+16,&name,8)||name!=0xf6d4fcb9b1a6f05fULL||
       order.kind!=0x05a6c39d||order.source||order.flags||order.base!=price.edition->base||
       order.units!=1||order.charge!=included||!get(order.attachments,list,read)||
       list.type!=image+0xabc4750||!stockdb::region(list.element,24)||list.stride!=8||list.flags!=1||
       !list.count||list.count>96||list.capacity!=list.count)return 0;
    Ptr rows[96]{},target=0;
    if(!stockdb::region(order.attachments,sizeof list+list.count*8)||
       !read(order.attachments+sizeof list,rows,list.count*8))return 0;
    for(unsigned j=0;j<list.count;++j){
        Attachment item{};
        if(!get(rows[j],item,read)||item.type!=list.element||item.units!=1||!item.sku)return 0;
        if(item.sku==price.edition->item){
            if(target||item.charge!=stockdb::buy||item.flags||item.slot!=0x655ed677)return 0;
            target=rows[j];
        }else if(item.charge!=included)return 0;
    }
    return target;
}
}
