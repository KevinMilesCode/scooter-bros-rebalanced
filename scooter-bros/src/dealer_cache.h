#pragma once
#include "dealer_specs.h"
namespace dealer {
// Read only the identity of a cached setup. The game caps the number of
// retained setups independently of the number of free parking bays.
struct SavedKeys {
    Id keys[1024]{},count=0,kit=0;
    bool read(Id target){
        stored::Index pool{},verify{};
        const U address=api->title_base+stored::poolRva;
        if(!readTitle(address,&pool,sizeof pool)||pool.count>pool.limit||pool.limit>1024)return false;
        U rows[1024];
        count=pool.count;kit=0;
        if(!count)return true;
        if(!stored::valid(pool.entries,count*8)||!readTitle(pool.entries,rows,count*8))return false;
        for(unsigned i=0;i<count;++i){
            Id info[3]{};
            if(!stored::valid(rows[i],sizeof(stored::State))||!readTitle(rows[i]+16,info,sizeof info))return false;
            keys[i]=info[0];
            if(keys[i]==target){
                if(kit||!info[2]||info[2]==UINT32_MAX)return false;
                kit=info[2];
            }
        }
        return readTitle(address,&verify,sizeof verify)&&!std::memcmp(&pool,&verify,sizeof pool);
    }
};
// Only for an aborted Carma staging operation or a finished Carma buyback.
// Never touch a key that another registration still uses.
bool retireState(Id key,U model,const fleet::Roster& live){
    if(!key||key==UINT32_MAX||!bank::inDispatch||!live.ready()||session::stale()||delivery::job.active())return false;
    for(unsigned i=0;i<live.size;++i){
        const auto& setup=live.cars[i].setup;
        if(setup.key()==key||setup.serial()==key)return false;
    }
    const auto* entry=listing(model);
    SavedKeys old{},now{};
    if(!entry||!old.read(key))return false;
    if(!old.kit)return true;
    if(old.kit!=specs[entry-stock].kit||session::stale())return false;
    if(!invoke(0xbcffb9aacdad9eae,{key}).ok||!now.read(key)||now.kit||old.count!=now.count+1)return false;
    unsigned n=0;
    for(unsigned i=0;i<old.count;++i)
        if(old.keys[i]!=key&&old.keys[i]!=now.keys[n++])return false;
    return n==now.count;
}
}
