#pragma once
// These are the named service help and offer entries from the English
// catalog. The host owns the strings only for this VISE session.
namespace words {
struct Entry {uint32_t key; const char* text; bool active;};
Entry entries[]={
    {0xec1bc5b6,"Call Joey from Contacts to return your Ganado. A damaged truck needs a garage repair. A wreck can come back barely running.",false},
    {0x85430731,"Choose Delivery only to keep damage where available, or Delivery + repair. A repair includes the garage price and a 20% service fee. Review the total before you pay with BuckMe.",false},
    {0xa1e907d0,"Pay per request with BuckMe. Premium is unavailable. Existing members can return Premium for $12,500.",false},
    {0x09c215a1,"Premium unavailable",false},
    {0xd9a9b57c,"Repairs unavailable. Visit a garage.",false},
    {shop::tune,"Garage required",false},
    {shop::repair,"Repair quote",false},
    {shop::row::label,"Repair quote",false}
};
double next=0;
void sync(bool active){
    const auto* h=bank::bridge.load();
    if(!h||!bank::inDispatch||session::stale())return;
    if(elapsed<next&&next-elapsed<=.5&&active)return;
    next=elapsed+.5;
    for(auto& e:entries){
        bool want=active&&((e.key==shop::repair||e.key==shop::row::label)?shop::garage.open()&&shop::stationDisabled():(e.key==shop::minorText||e.key==shop::tune)?shop::stationDisabled():useApp());
        if(e.key==0xec1bc5b6)want=want&&chapter::current()==chapter::first;
        if(want==e.active)continue;
        vise_native_ctx_v1 ctx{};
        ctx.size=sizeof ctx;ctx.arg_count=want?2:1;ctx.args[0]=e.key;
        if(want)ctx.args[1]=reinterpret_cast<uintptr_t>(e.text);
        const auto id=want?0x5649534554584C31ULL:0x5649534554584C30ULL;
        if(h->invoke_native(h->ctx,id,&ctx)==VISE_OK&&ctx.return_count&&ctx.returns[0]){
            e.active=want;
            if(api->config.get_bool(api->config.ctx,recording)){
                char line[76];
                std::snprintf(line,sizeof line,"LabelV1 key=%08x override=%d",e.key,int(want));
                perf.note(line);
            }
        }
    }
}
}
