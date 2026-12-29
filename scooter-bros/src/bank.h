#pragma once
#include "vise.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cstdint>
namespace bank {
inline std::atomic<const vise_host_api_v1*> bridge{nullptr};
void dispatch(void*,double);
inline vise_status_t start(const vise_host_api_v1* h,vise_plugin_info_v1* p) {
    if(!p||!h||h->size<sizeof(*h)||h->abi_major!=1||h->abi_minor<10||!h->invoke_native||!h->register_tick)
        return VISE_ERR_ABI_MISMATCH;
    static constexpr char name[]="Vehicle Ownership Rebalanced";
    static constexpr char version[]="0.23.2";
    *p={sizeof(*p),1,10,{name,sizeof(name)-1},{version,sizeof(version)-1},{"",0}};
    vise_handle_t handle{};
    if(h->register_tick(h->ctx,dispatch,nullptr,&handle)!=VISE_OK)return VISE_ERR_UNAVAILABLE;
    bridge.store(h);
    return VISE_OK;
}
inline void stop(const vise_host_api_v1*){bridge.store(nullptr);}
inline void attach(const pengvin_host_api_t* h){
    if(!h->events.emit)return;
    char json[256];
    std::snprintf(json,sizeof json,
        R"({"name":"scooter-bros","init":"0x%llx","shutdown":"0x%llx"})",
        (unsigned long long)uintptr_t(start),(unsigned long long)uintptr_t(stop));
    h->events.emit(h->events.ctx,PENGVIN_UTF8_LIT("vise:register_plugin"),
                   {reinterpret_cast<const uint8_t*>(json),std::strlen(json)},PENGVIN_EVENT_EXCLUDE_SELF);
}
constexpr uint64_t balanceId=0x5649534542414E4B;
inline thread_local bool inDispatch=false;
// VISE::_ADD_CASH reports the resulting pocket balance. A zero delta
// only reads. This path never touches the house stash or the bank.
inline int wallet(int delta=0){
    auto h=bridge.load();
    if(!h||!inDispatch)return -1;
    vise_native_ctx_v1 data{};
    data.size=sizeof data;data.arg_count=2;
    data.args[0]=0x96f2de61u;data.args[1]=uint64_t(int64_t(delta));
    if(h->invoke_native(h->ctx,0x5649534543415331ULL,&data)!=VISE_OK||
       data.return_count!=1||data.returns[0]>999999999)return -1;
    return int(data.returns[0]);
}
inline uint64_t textLabel(uint32_t key,char* buffer,unsigned size){
    auto h=bridge.load();
    if(!h||!inDispatch)return 0;
    vise_native_ctx_v1 data{};
    data.size=sizeof data;data.arg_count=3;
    data.args[0]=key;data.args[1]=uintptr_t(buffer);data.args[2]=size;
    if(h->invoke_native(h->ctx,0x5649534554584C47ULL,&data)!=VISE_OK||data.return_count!=1)return 0;
    return data.returns[0];
}
inline int balance(){
    auto h=bridge.load();
    if(!h||!inDispatch)return -1;
    vise_native_ctx_v1 data{};
    data.size=sizeof data;
    data.arg_count=1;
    data.args[0]=0;
    if(h->invoke_native(h->ctx,balanceId,&data)!=VISE_OK||data.return_count!=1||
       data.returns[0]>999999999)return -1;
    return int(data.returns[0]);
}
}
