#pragma once
// Native queries made during the short transition from the phone to the list,
// the list to a service, or a Request. Never change a global unlock or save flag.
// Keep the inputs before the script can reuse its argument cells for results.
namespace route {
enum Index : unsigned {Unlock,Flag,Visible,Award,Quantity,PackedBool,PackedInt,StatBool,StatInt,
    Costs,CostIndex,Cost,ShopCost,Register,Notify,Count};
constexpr U names[]={
    0x49FBF18A3B499F38,0xF79734D90E203BC7,0x8A50F6947A775EB4,
    0x97EF00AE2929FDB1,0x0368842118780FA2,0x1AAAD5644BD46B02,0x89E617DC04FBE9CF,
    0x518C0B70EE4A192D,0x37FD10C1898043D5,0x6D2FBEBBFE02252C,0x985DA88A988D57C3,
    0x0307BB72CAD44418,0xD69755B93B2427DE,0xA6F162820AC173A1,0x507C851CDE6B95C6};
constexpr const char* tags[]={"unlock","flag","visible","award","quantity","packed_bool","packed_int",
    "stat_bool","stat_int","costs","cost_index","cost","shop_cost","register","notify"};
static_assert(sizeof(names)/sizeof(U)==Count&&sizeof(tags)/sizeof(*tags)==Count);
U handles[Count]{};
struct Gate {
    struct Row {unsigned op=0,key=0,value=0,caller=0;};
    uintptr_t origin=0;
    static uintptr_t thread(){return api->natives.script_thread?api->natives.script_thread():0;}
    Row rows[48]{};
    unsigned phase=0,size=0,sent=0,checks=0;
    unsigned flags=0;
    bool monitor=false;
    void sample(unsigned pos){
        unsigned bits{};
        if(phase!=2||!active()||!focus.serviceBits(readTitle,bits))return;
        if(!monitor||flags!=bits){
            monitor=true;flags=bits;add(Count,pos,bits);
        }
    }
    double until=0;
    bool enabled=false;
    void start(unsigned p){
        if(!enabled)return;
        if(phase==p&&elapsed<until)return;
        origin=thread();phase=p;size=sent=checks=0;until=elapsed+.55;monitor=false;sample(0);
    }
    bool active()const{return enabled&&phase&&elapsed<until&&checks<128&&size<48;}
    void add(unsigned op,unsigned key,unsigned value){
        if(!active())return;
        ++checks;
        uintptr_t current=thread();
        unsigned caller=!origin||!current||op==Count?0u:current==origin?1u:2u;
        for(unsigned i=0;i<size;i++)
            if(rows[i].op==op&&rows[i].key==key&&rows[i].value==value&&rows[i].caller==caller)return;
        rows[size++]={op,key,value,caller};
    }
    void flush(){
        if(!phase)return;
        sample(1);
        for(;sent<size;++sent){
            auto x=rows[sent];
            char line[125];
            std::snprintf(line,sizeof line,"RouteV1 phase=%u query=%s id=%08x result=%u caller=%u",phase,x.op==Count?"layout_bits":tags[x.op],x.key,x.value,x.caller);
            perf.note(line);
        }
        if(elapsed>=until){
            char line[96];
            std::snprintf(line,sizeof line,"RouteV1 phase=%u checks=%u distinct=%u",phase,checks,size);
            perf.note(line);phase=0;
        }
    }
} gate;
struct Call { uint32_t key=0;U output=0;bool set=false; } pending[Count]{};
bool before(uintptr_t id,U,const U* a,uint32_t n,U* out){
    if(id>=Count)return false;
    if(checkout.address&&(id==Notify||id==Register||id==Unlock))checkout.transition();
    auto& c=pending[id];c={};
    if(session::stale()||!a||!n)return false;
    // Separate the station tune-up from the standard garage service. No
    // currency component is edited. Guard the actual purchase separately.
    if(out&&uint32_t(a[0])==shop::tune&&
       ((id==Costs&&n==2)||(id==CostIndex&&n==5)||(id==Cost&&n==3))&&shop::stationDisabled()){
        shop::state.denyStation(1u<<(14+id-Costs));
        *out=0;return true;
    }
    if(out&&uint32_t(a[0])==shop::repair&&
       ((id==Costs&&n==2)||(id==CostIndex&&n==5)||(id==Cost&&n==3))&&shop::garage.observe()){
        *out=0;return true;
    }
    if(id==Flag&&uint32_t(a[0])==0x1788b774u)checkout.dispatchCheck();
    if(!gate.enabled)return false;
    if(id>=Costs&&id<=ShopCost)purchase::lookup(unsigned(id),uint32_t(a[0]));
    if(!gate.active())return false;
    uint32_t key=uint32_t(a[0]);
    if(id==Register||id==Notify){
        gate.sample(2+unsigned(id));
        if(n!=(id==Register?2u:1u))return false;
        U object=a[id==Register?1:0],type{};
        uint32_t cls{};
        if(stockdb::region(object,8)&&readTitle(object,&type,8)&&stockdb::region(type,28)&&readTitle(type+24,&cls,4))
            gate.add(unsigned(id),cls,id==Register?key:0);
        return false;
    }
    if(id==Award||id==Quantity){
        if(n!=2)return false;
        key=uint32_t(a[1]);
    }
    if(id==StatBool||id==StatInt){
        if(n!=2||a[0]<65536||a[1]<65536||!readTitle(a[0],&key,4))return false;
        c.output=a[1];
    }
    if(id>=Costs&&!purchase::relevant(key))return false;
    c.key=key;c.set=true;return false;
}
void after(uintptr_t id,U,const U*,uint32_t,const U* result){
    if(id>=Count||!pending[id].set)return;
    auto c=pending[id];pending[id]={};
    if(!result||!gate.active())return;
    uint32_t v=uint32_t(*result);
    if(c.output){
        if(!(v&255))return;
        v=0;
        if(!readTitle(c.output,&v,id==StatBool?1:4))return;
    }
    // A small integer is needed to distinguish remaining uses from membership.
    // No balances, addresses or unbounded statistic values enter the log.
    if(v>10)v=11;
    gate.sample(2+unsigned(id));
    gate.add(unsigned(id),c.key,v);
}
}
