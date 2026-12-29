#pragma once
#include "dealer_options.h"

namespace dealer {
constexpr Id primaryPaint=0xfdb508cb;
bool supportsPaint(Ref car,Id item){
    alignas(16) U array[16]{};
    if(!invoke(0xe51d7285c47a12d1,{car.a,car.b,primaryPaint,U(array)}).ok)return false;
    struct Layout {Id count,capacity,stride;} h{};
    if(!stored::valid(array[0],40+4096*4)||!readTitle(array[0]+8,&h,sizeof h)||
       h.stride!=4||!h.count||h.count>h.capacity||h.count>4096)return false;
    Id items[4096];
    if(!readTitle(array[0]+40,items,h.count*4))return false;
    return std::find(items,items+h.count,item)!=items+h.count;
}
bool selectedPaint(Ref car,Id item){
    auto result=invoke(0x5f92584040affa8b,{car.a,car.b,primaryPaint});
    return result.ok&&Id(result.data.a)==item;
}

// A live paint change can succeed even when capture loses an attachment.
// Verify the game's stored parts on this unique new key before reserving a bay.
bool capturedPaint(Id key,Id item){
    using namespace stored;
    Index pool{},verify{};
    const auto address=api->title_base+poolRva;
    if(!readTitle(address,&pool,sizeof pool)||!pool.count||pool.count>pool.limit||
       pool.limit>1024||!stored::valid(pool.entries,8*pool.count))return false;
    Ptr rows[1024]{},target=0;
    if(!readTitle(pool.entries,rows,pool.count*8))return false;
    for(unsigned j=0;j<pool.count;++j){
        Id candidate=0;
        if(!stored::valid(rows[j],sizeof(State))||!readTitle(rows[j]+16,&candidate,4))return false;
        if(candidate!=key)continue;
        if(target)return false;
        target=rows[j];
    }
    struct Record {uint64_t flags,kept;Id id,pad,spec,kit;Index mods;} record{},again{};
    static_assert(offsetof(Record,mods)==0x20);
    if(!target||!readTitle(target,&record,sizeof record)||record.id!=key)return false;
    const auto parts=record.mods;
    Id items[512];
    if(!(record.flags&record.kept&2)||!parts.count||parts.count>parts.limit||parts.limit>512||
       !stored::valid(parts.entries,4*parts.count)||!readTitle(parts.entries,items,4*parts.count))return false;
    return std::count(items,items+parts.count,item)==1&&
        readTitle(target,&again,sizeof again)&&!std::memcmp(&record,&again,sizeof record)&&
        readTitle(address,&verify,sizeof verify)&&!std::memcmp(&pool,&verify,sizeof pool);
}
}
