#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "scooter_focus.h"
// Title timestamp 1794606036. Compare the stored-state row with the
// vehicle's serial and save key. Return raw part damage, never a quote.
namespace stored {
using Word=uint32_t;
using Ptr=uintptr_t;
constexpr Ptr poolRva=0xa4b9c28;
struct Index {Word limit,count;Ptr entries;};
struct Map {Word buckets,occupied;Ptr data;};
struct State {
    uint64_t flags,kept;
    Word key,reserved,spec,preset;
    unsigned char other[0x30];
    Map damage;
};
struct Part {Word key;float damage;};
struct Block {unsigned char control[16];Part slot[16];};
static_assert(sizeof(Index)==16&&offsetof(State,damage)==0x50&&sizeof(Block)==144);
struct Snapshot {
    enum Match {missing,serial,save} match=missing;
    Word spec=0,preset=0;
    unsigned count=0;
    uint64_t flags=0;
    Part parts[128]{};
    const float* find(Word key)const{
        for(unsigned i=0;i<count;++i)if(parts[i].key==key)return &parts[i].damage;
        return nullptr;
    }
    const float* shell()const{return find(0x7570e9f7);}
};
inline bool valid(Ptr p,size_t bytes){return !(p&7)&&p>=65536&&p<0x800000000000ull-bytes;}
template<class Read>
bool lookup(Ptr image,scooter::Identity car,Read read,Snapshot& out){
    out={};
    Index pool{};
    if(!car.valid()||car.serial==car.saveKey||!valid(image,poolRva+16)||
       !read(image+poolRva,&pool,sizeof pool)||!pool.count||
       pool.count>pool.limit||pool.limit>1024||!valid(pool.entries,pool.count*8))return false;
    Ptr states[1024]{},target=0;
    if(!read(pool.entries,states,pool.count*8))return false;
    Word found=0;
    for(unsigned i=0;i<pool.count;++i){
        Word key=0;
        if(!valid(states[i],sizeof(State))||!read(states[i]+16,&key,4))return false;
        if(key!=car.serial&&key!=car.saveKey)continue;
        if(target)return false;
        target=states[i];found=key;
    }
    State row{};
    if(!target||!read(target,&row,sizeof row)||row.key!=found||!(row.flags&row.kept&0x40))return false;
    auto m=row.damage;
    if(!m.buckets||m.buckets>32||(m.buckets&(m.buckets-1))||
       !m.occupied||m.occupied>128||m.occupied>m.buckets*16||
       !valid(m.data,m.buckets*sizeof(Block)))return false;
    Snapshot result;
    result.match=found==car.serial?Snapshot::serial:Snapshot::save;
    result.flags=row.flags;result.spec=row.spec;result.preset=row.preset;
    for(unsigned b=0;b<m.buckets;++b){
        Block block{};
        if(!read(m.data+b*sizeof(Block),&block,sizeof block))return false;
        for(unsigned i=0;i<16;++i){
            if(block.control[i]&128)continue;
            auto p=block.slot[i];
            if(!p.key||p.key==UINT32_MAX||block.control[i]!=(p.key&127)||
               !std::isfinite(p.damage)||p.damage<=0||result.count>=m.occupied||
               result.find(p.key))return false;
            result.parts[result.count++]=p;
        }
    }
    State verify{};Index current{};
    if(result.count!=m.occupied||!read(target,&verify,sizeof verify)||
       std::memcmp(&row,&verify,sizeof row)||!read(image+poolRva,&current,sizeof current)||
       std::memcmp(&pool,&current,sizeof pool))return false;
    out=result;
    return true;
}
}
