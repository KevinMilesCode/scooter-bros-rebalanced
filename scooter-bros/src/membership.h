#pragma once
// Single-player 1.0.2.1. Only the title loads and saves story containers.
// The save registration is read-only. Bind a refund to this specific load.
namespace membership {
using I=uint32_t;
constexpr U key=0x5cbbfa518c5e82acULL,registration=0x4EA87858C27B335AULL;
constexpr I price=12500;
struct Plan {
    I purchase,day,uses;
    bool operator==(Plan b)const{return purchase==b.purchase&&day==b.day&&uses==b.uses;}
    bool owned()const{return purchase&&purchase!=UINT32_MAX&&day!=UINT32_MAX&&uses<=100;}
};
static_assert(sizeof(Plan)==12);
template<class T>bool fetch(U p,T& result){
    return p>=65536&&p<0x800000000000ULL-sizeof(T)&&
        api->memory.read(p,reinterpret_cast<uint8_t*>(&result),sizeof(T));
}
template<class T>T value(U p){T out{};fetch(p,out);return out;}
struct Row {U id,data;};
bool readPlan(Plan& plan){
    const U table=api->title_base+0x7bc4468;
    const auto n=value<I>(table);
    const auto entries=value<U>(table+8);
    if(!entries||!n||n>4096)return false;
    for(I i=0;i<n;i++){
        Row row{};
        if(!fetch(entries+sizeof(Row)*i,row))return false;
        if(row.id!=key)continue;
        return value<U>(row.data)==api->title_base+0x630bc10&&value<uint16_t>(row.data+8)==1&&
            fetch(value<U>(row.data+16),plan);
    }
    return false;
}
struct Refund {
    Plan plan{};
    U generation=0,location=0;
    bool pending=false,sent=false,closed=false;
    int before=-1;
    Ref player{};
    double shown=0,deadline=0,next=0;
    bool current()const {
        return generation&&generation==session::applied&&session::handle&&!session::stale();
    }
    bool wanted()const {return current()&&plan.owned()&&!closed;}
    // A membership must match both the registered section and the typed
    // gameplay object. Search once in bounded chunks after load, never by
    // absolute heap offsets or a phone's temporary Premium presentation.
    U base=0,size=0,pos=0,mirror=0;
    bool found=false;
    bool arena()const{
        return base&&base==value<U>(api->title_base+0xabce178)&&size==value<U>(api->title_base+0xabce1b0);
    }
    bool copyType(U p)const{
        if(p<base+8||p>base+size-12||(p&7))return false;
        const U type=value<U>(p-8);
        return type>=65536&&type<0x800000000000ULL-120&&!(type&7)&&
            value<U>(type+16)==0x56363ce79c66fa4cULL&&value<I>(type+24)==0x0f7bfa74&&
            value<uint16_t>(type+112)==24;
    }
    bool typed(U p)const{
        if(p<base+264||p>base+size-12||(p&7))return false;
        const U type=value<U>(p-264);
        return type>=65536&&type<0x800000000000ULL-120&&!(type&7)&&
            value<U>(type+16)==0x2051f5e3c2e1b958ULL&&value<I>(type+24)==0x2292d122&&
            value<uint16_t>(type+112)==784;
    }
    bool matches(Plan p)const{
        Plan now{};
        return current()&&arena()&&typed(location)&&fetch(location,now)&&now==p&&
            copyType(mirror)&&fetch(mirror,now)&&now==p;
    }
    void resetScan(){
        base=size=location=mirror=pos=0;found=false;
    }
    void scan(){
        if(!wanted()||pending||sent||elapsed<1)return;
        if(found){
            if(elapsed>=next){next=elapsed+1;if(!matches(plan))resetScan();}
            return;
        }
        if(!base){
            if(elapsed<next)return;
            scooter::Arena a{value<U>(api->title_base+0xabce178),value<U>(api->title_base+0xabce1b0)};
            if(!a.valid())return;
            base=a.base;size=a.size;
        }
        if(!arena()){resetScan();return;}
        static I chunk[32768];
        const U len=std::min<U>(sizeof chunk,size-pos);
        if(!readTitle(base+pos,chunk,len)){resetScan();next=elapsed+5;return;}
        for(U i=0;i<len/4;i+=2){
            if(chunk[i]!=plan.purchase)continue;
            U p=base+pos+4*i;
            Plan b{};
            if(!fetch(p,b)||!(b==plan))continue;
            if(copyType(p)){
                if(mirror){closed=true;perf.note("ReturnV1 ambiguous stored plan, no refund");return;}
                mirror=p;
                continue;
            }
            if(!typed(p))continue;
            if(location){closed=true;perf.note("ReturnV1 ambiguous plan, no refund");return;}
            location=p;
        }
        pos+=len;
        if(pos<size)return;
        if(!matches(plan)){resetScan();next=elapsed+10;return;}
        found=true;next=elapsed+1;
        perf.note("ReturnV1 verified saved and active Premium");
    }
    bool render(){
        if(!wanted()||!found||!focus.listPage()||focus.field(0x168/4)!=price)return false;
        const bool offer=!pending&&!sent;
        if(!handset.painted||handset.previous.state!=invoice::refund)shown=elapsed;
        if(!handset.display(0,{"","",0,0,0,0,offer?invoice::refund:invoice::waiting,offer}))return false;
        return true;
    }
    bool event(U packet,I action){
        if(action!=0x2550b557||!focus.listPage()||!handset.painted||
           (handset.previous.state!=invoice::refund&&handset.previous.state!=invoice::waiting))return false;
        // Consume only this list's review event as Back. No service quote
        // or order exists. Never charge on opening the app or going Back.
        const I back[]={3,0x728e4b44};
        if(!api->memory.write||!api->memory.write(packet+4,reinterpret_cast<const uint8_t*>(back),sizeof back))return false;
        if(wanted()&&found&&!pending&&!sent&&elapsed-shown>=.65&&matches(plan)&&
           handset.previous.state==invoice::refund&&focus.field(0x168/4)==price){
            pending=true;deadline=elapsed+4;player=invoke(0x6471F11FF69D8A77).data;
            perf.note("ReturnV1 accepted from Scooter Bros");
        }
        return true;
    }
    int transfer(bool issue)const {
        const auto* h=bank::bridge.load();
        if(!h||!bank::inDispatch||!current())return -1;
        vise_native_ctx_v1 args{};args.size=sizeof args;args.arg_count=issue;args.args[0]=price;
        auto id=issue?0x56495345424B4352ULL:0x56495345424B524DULL;
        if(h->invoke_native(h->ctx,id,&args)!=VISE_OK||args.return_count!=1||args.returns[0]>INT32_MAX)return -1;
        return int(args.returns[0]);
    }
    bool set(Plan old,Plan to)const {
        if(!api->memory.write||!matches(old))return false;
        auto change=[&](U where,Plan a,Plan b){
            Plan observed{};
            return current()&&arena()&&fetch(where,observed)&&observed==a&&
                api->memory.write(where,reinterpret_cast<const uint8_t*>(&b),sizeof b)&&
                fetch(where,observed)&&observed==b;
        };
        if(change(location,old,to)&&change(mirror,old,to)&&matches(to))return true;
        if(typed(location))change(location,to,old);
        if(copyType(mirror))change(mirror,to,old);
        return false;
    }
    void cancel(){
        pending=false;
        show("Premium kept. Try again in free roam.");
        show("BuckMe needs room for $12,500.");
    }
    void uncertain(){
        pending=sent=false;closed=true;
        show("Refund unconfirmed. No automatic retry.");
        show("Check BuckMe before saving.");
    }
    void settle(bool active){
        if(!current()||(!pending&&!sent))return;
        if(!sent&&!active){pending=false;return;}
        if(sent&&elapsed<next)return;
        const bool same=player.valid()&&invoke(0x6471F11FF69D8A77).data==player;
        if(sent){
            if(!same||elapsed>deadline||!matches({})){uncertain();return;}
            next=elapsed+.15;
            int now=bank::balance();
            if(now<0||now==before)return;
            if(now-before!=int(price)){uncertain();return;}
            sent=false;
            perf.note("ReturnV1 membership cleared, BuckMe delta=12500 verified");
            show("Premium ended. $12,500 refunded to BuckMe.");
            return;
        }
        if(elapsed>deadline||!same){cancel();return;}
        if(focus.bound())return;
        if(!freeRoam()||delivery::job.active()||shop::garage.guards()||
           !invoke(0xF5B05E48C919637E).no()||!matches(plan)){cancel();return;}
        before=bank::balance();
        if(before<0||before>999999999-int(price)||transfer(false)<int(price)){cancel();return;}
        // One guarded mutation on the script thread. An unverified write
        // or a failed preflight cannot authorize a bank call.
        pending=false;closed=true;
        if(!set(plan,{})){
            if(matches(plan)||set({},plan))cancel();else uncertain();
            return;
        }
        sent=true;next=elapsed+.15;deadline=elapsed+8;
        int result=transfer(true);
        if(result!=int(price)){
            if(result<=0&&bank::balance()==before&&set({},plan)){
                sent=false;show("Refund failed. Premium restored.");
                show("Check BuckMe before saving.");
            }else uncertain();
            return;
        }
        perf.note("ReturnV1 one credit accepted, awaiting balance");
    }
} refund;
U handle=0;
bool observe(uintptr_t,U hash,const U* args,I n,U*){
    if(hash!=registration||!args||n!=4||args[2]!=4||!args[3])return false;
    const U type=value<U>(args[3]+16);
    if(!type||value<U>(type+16)!=key||value<I>(type+24)!=0x66b04b32||
       value<uint16_t>(type+112)!=12)return false;
    const U generation=session::epoch.load();
    if(!generation||generation==refund.generation)return false;
    Plan loaded{};
    if(!readPlan(loaded)||generation!=session::epoch.load())return false;
    refund={};refund.generation=generation;refund.plan=loaded;
    perf.note(loaded.owned()?"ReturnV1 loaded Premium":"ReturnV1 no Premium purchase");
    return false;
}
}
