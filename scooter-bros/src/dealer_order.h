#pragma once
#include "dealer_paint.h"
#include "dealer_cache.h"
namespace dealer {
struct Bay {
    fleet::Guid garage{};
    Id property=0,slot=0;
    unsigned number=0;
    bool same(const Bay& b)const{
        return garage==b.garage&&property==b.property&&slot==b.slot;
    }
};
struct Map {
    Bay bays[96]{};
    unsigned count=0;
    bool owned=false;
    bool build(const fleet::Roster& r){
        count=0;owned=false;
        if(!r.ready())return false;
        for(unsigned i=0;i<r.parentCount;++i){
            const auto& location=r.locations[i];
            if(location.collection!=0xbad2e902u||location.kind!=0x8d67a626||
               !garageName(location.property))continue;
            auto size=capacity(location.container);
            if(!size)continue;
            owned=true;
            bool used[3]{};
            for(unsigned j=0;j<r.size;++j){
                auto& car=r.cars[j];
                if(!(car.row.parent==r.parents[i]))continue;
                unsigned k=0;while(k<size&&car.row.slot!=dealer::bays[k])++k;
                if(k==size||used[k]||car.property!=location.property)return false;
                used[k]=true;
            }
            for(unsigned j=0;j<size;++j){
                if(used[j])continue;
                if(count==96)return false;
                bays[count++]={r.parents[i],location.property,dealer::bays[j],j+1};
            }
        }
        std::sort(bays,bays+count,[](const Bay& a,const Bay& b){
            int order=std::strcmp(garageName(a.property),garageName(b.property));
            return order?order<0:a.number<b.number;
        });
        return true;
    }
    bool has(const Bay& b)const{
        for(unsigned i=0;i<count;++i)if(b.same(bays[i]))return true;
        return false;
    }
};
bool currentInventory(fleet::Roster& out){
    fleet::Reader reader;
    fleet::Search s;
    auto inv=reader.current();
    if(!inv||!s.startAll(inv,reader.root(inv)))return false;
    s.advance(reader,inv,768);
    if(!s.roster.ready()||s.ongoing()||session::stale()||reader.current()!=inv)return false;
    out=s.roster;
    return true;
}
bool sameGarages(const fleet::Roster& a,const fleet::Roster& b){
    if(!a.consistent(b))return false;
    for(unsigned i=0;i<a.parentCount;++i){
        unsigned j=0;
        while(j<b.parentCount&&!(b.parents[j]==a.parents[i]))++j;
        if(j==b.parentCount||std::memcmp(&a.locations[i],&b.locations[j],sizeof(a.locations[i])))return false;
    }
    return true;
}
bool receiptRoom(const fleet::Roster& r,const titles::Ledger& book){
    return r.ready()&&r.size<fleet::Roster::limit&&book.count<titles::maximum;
}
struct Order {
    enum Step {Idle,Loading,Creating,Stored,Assigning,Fitting,Debit};
    Step stage=Idle;
    bool blocked=false;
    carma::Milestone reached=carma::Milestone::none;
    uint64_t previousSpend=0;
    uint64_t epoch=0;
    fleet::Roster before{};
    Bay bay{};
    Ref player{},temp{};
    NativeOrder native{};
    fleet::Guid newId{};
    titles::Record receipt{};
    const Listing* car=nullptr;
    Id spec=0,key=0,serial=0,job=0;
    Id paint=0;
    unsigned ticks=0;
    int balance=0,total=0;
    double until=0;
    float xyz[4]{};
    bool busy()const{return stage!=Idle;}
    static bool valid(Id n){return n&&n!=UINT32_MAX;}
    void log(const char* msg)const{
        char s[192];
        std::snprintf(s,sizeof s,"DealerV2 %s stage=%u item=%08x property=%08x serial=%u price=%d",msg,
            unsigned(stage),spec,bay.property,serial,total);perf.note(s);
    }
    bool bridge(U id,std::initializer_list<U> words,vise_native_ctx_v1& result){
        auto* host=bank::bridge.load();
        if(!bank::inDispatch||!host||session::stale()||epoch!=session::applied)return false;
        result={};result.size=sizeof result;
        for(auto arg:words)result.args[result.arg_count++]=arg;
        return host->invoke_native(host->ctx,id,&result)==VISE_OK;
    }
    Id call(U id,std::initializer_list<U> words){
        vise_native_ctx_v1 answer{};
        if(!bridge(id,words,answer))return 0;
        if(id==giveItem||id==setItemData){
            char line[120];std::snprintf(line,sizeof line,"DealerV2 %s result count=%u ticket=%u",id==giveItem?"bay":"attach",answer.return_count,Id(answer.returns[0]));
            perf.note(line);
        }
        if(answer.return_count<1)return 0;
        return Id(answer.returns[0]);
    }
    bool context(bool sameDriver=true){
        fleet::Reader reader;
        const auto ped=invoke(0x6471F11FF69D8A77);
        return epoch==session::applied&&!session::stale()&&ped.ok&&ped.data.valid()&&
            (!sameDriver||ped.data==player)&&reader.current()==before.owner&&reader.root(before.owner)==before.root&&
            !delivery::job.active()&&!checkout.address&&!shop::garage.open()&&!registry::app.sent&&
            get(0x18AFB44582A4E077,ped.data).no()&&freeRoam();
    }
    bool unchanged(){
        Map m;fleet::Roster now{};
        return context()&&bank::balance()==balance&&currentInventory(now)&&
            sameGarages(before,now)&&m.build(now)&&m.has(bay);
    }
    bool begin(const Listing& order,const Bay& dest,const fleet::Roster& snapshot,int funds,unsigned finish=0,int quoted=0){
        if(finish>=std::size(finishes))return false;
        if(busy()||blocked||order.price<=0)return false;
        titles::Ledger saved{};
        auto model=catalog(order.model);
        if(!model||!session::snapshot(saved)||!receiptRoom(snapshot,saved)||
            (order.memberPrice&&!saved.history.premium())||
            !invoke(0xf848f103c6d37271,{order.model}).yes())return false;
        const int amount=order.total(saved.history.premium());
        if(amount<=0||funds<amount||(quoted&&amount!=quoted))return false;
        *this=Order{};total=amount;paint=finishes[finish].item;car=&order;bay=dest;balance=funds;spec=model->spec;
        before=snapshot;epoch=session::applied;player=invoke(0x6471F11FF69D8A77).data;
        if(!unchanged()||stockdb::listPrice(api->title_base,spec,readTitle)!=order.price){log("recheck refused");return false;}
        const auto n=invoke(0x6D2FBEBBFE02252C,{spec,0});
        if(!n.ok||!n.data.a||n.data.a>32)return false;
        unsigned supported=0;
        for(unsigned i=0;i<n.data.a;++i){
            alignas(16) U cost[128]{};
            if(invoke(0x985DA88A988D57C3,{spec,i,U(cost),0,0}).yes()&&Id(cost[0])==includedCost)++supported;
        }
        if(supported!=1||!invoke(0x9db903cf05d701c5,{order.model}).ok)return false;
        stage=Loading;until=elapsed+10;log("confirmed");return true;
    }
    void releaseStage(){
        call(0x5649534554525831,{job});job=0;
        Ref del=temp;invoke(0x73b58f071df56f62,{U(&del)});
    }
    const char* paintError(){
        log("finish unavailable");releaseStage();error("canceled before storage");
        return "Finish unavailable for this model. Try Dealer choice. No charge.";
    }
    const char* error(const char* reason,bool review=false){
        log(reason);
        if(stage<Assigning&&epoch==session::applied&&!session::stale()){
            if(job)call(0x5649534554524331,{job});
            if(valid(key)&&car&&stage==Stored){
                fleet::Roster current{};
                if(!currentInventory(current)||!sameGarages(before,current)||!retireState(key,car->model,current))
                    log("unverified staging cache retained");
            }
            if(car)invoke(0xd742b065b5269106,{car->model});
        }
        blocked=review;stage=Idle;
        return review?"Order unconfirmed. Reload your earlier save before continuing.":"Order canceled. No payment taken.";
    }
    bool singleNew(fleet::Vehicle& v){
        fleet::Roster now;
        if(!currentInventory(now))return false;
        auto found=now.find(newId);
        if(!found||!now.consistent(before,found)||found->row.item!=spec||
           !found->ordinaryGarage()||found->property!=bay.property||found->row.slot!=bay.slot||
           !(found->row.parent==bay.garage)||found->setup.serial()!=serial||found->setup.key()!=key||
           !(found->setup.fields[9]&32)||found->setup.repair())return false;
        v=*found;return true;
    }
    const char* poll(bool visible){
        if(!busy())return nullptr;
        if(session::stale()||epoch!=session::applied)return error("story changed",stage>=Assigning);
        if(elapsed>until)return error("timeout",stage>=Assigning);
        if(stage==Loading){
            if(!visible||!context())return error("interrupted");
            if(!invoke(0x622a2e49ed7c4747,{car->model}).yes())return nullptr;
            auto coord=invoke(0x6c660bb25792a0f9,{player.a,player.b,0});
            if(!coord.ok)return error("position unavailable");
            std::memcpy(xyz,&coord.data,sizeof xyz);
            if(!std::isfinite(xyz[0]+xyz[1]+xyz[2]))return error("invalid position");
            // VISE returns the exact new handle for this request. No world
            // scan or nearby vehicle can substitute for it.
            xyz[2]-=12;Id z=0;std::memcpy(&z,&xyz[2],4);
            job=call(0x5649534554525631,{car->model,coord.data.a,z,0});
            if(!valid(job))return error("spawn declined");
            stage=Creating;return nullptr;
        }
        if(stage==Creating){
            if(!visible||!context())return error("interrupted");
            vise_native_ctx_v1 response{};
            if(!bridge(0x5649534554525231,{job},response)||response.return_count<3)return error("spawn failed");
            if(response.returns[0]==1)return nullptr;
            temp={response.returns[1],response.returns[2]};
            if(response.returns[0]!=2||!temp.valid())return error("spawn not returned");
            if(get(0x6def2c9a2589560c,temp).data.a!=car->model)return error("spawn model mismatch");
            const auto position=invoke(0x6c660bb25792a0f9,{temp.a,temp.b,0});
            float actual[4]{};std::memcpy(actual,&position.data,sizeof actual);
            if(!position.ok||!(std::abs(actual[0]-xyz[0])<.3f&&std::abs(actual[1]-xyz[1])<.3f&&
               std::abs(actual[2]-xyz[2])<3))return error("spawn moved");
            if(paint){
                // Allow the factory kit to settle, then apply just one primary item.
                if(++ticks<6)return nullptr;
                if(ticks==6){
                    if(!supportsPaint(temp,paint)||
                       !invoke(0xf8d9720ab9633c40,{temp.a,temp.b,paint,0}).ok)return paintError();
                    return nullptr;
                }
                if(ticks<12)return nullptr;
                if(!selectedPaint(temp,paint))return paintError();
            }
            // A tracked entity can be owned by the requesting script. Only
            // capture this request's exact result in its isolated location.
            log(get(0xb24b442eec7e6f09,temp).yes()?"script-owned staging":"dynamic staging");
            auto stored=invoke(0xb06b500dcd937238,{temp.a,temp.b,1});
            key=Id(stored.data.a);
            releaseStage();
            if(!stored.ok||!valid(key))return error("no stored state");
            stage=Stored;return nullptr;
        }
        if(stage==Stored){
            if(!get(0xd1f0e9882bd42914,temp).no())return nullptr;
            if(!visible||!unchanged())return error("garage changed");
            for(unsigned i=0;i<before.size;++i)if(before.cars[i].setup.key()==key)return error("key in use");
            if(paint&&!capturedPaint(key,paint)){
                error("stored finish missing");
                return "Could not store this finish. Try Dealer choice. No charge.";
            }
            if(paint)log("custom finish verified");
            auto baked=invoke(0xecab6cd21d966cc2,{key});
            if(!baked.ok||!valid(Id(baked.data.a)))return error("no setup");
            invoke(0xcb47a028930da6e8,{Id(baked.data.a)});
            native.prepare(bay.garage.words,bay.slot,spec);
            stage=Assigning;until=elapsed+10;
            const auto ticket=call(giveItem,{before.owner,U(&native.add)});
            invoke(0xd742b065b5269106,{car->model});
            if(!valid(ticket))return error("garage request unconfirmed",true);
            log("bay requested");return nullptr;
        }
        // Once the bay request is in flight, another driver can finish the
        // reviewed order only through the same story and shared inventory.
        if(!context(false))return nullptr;
        if(stage==Assigning){
            fleet::Reader reader;fleet::Row row{};
            for(unsigned i=0;i<4;++i){
                auto next=reader.child(before.owner,bay.garage,i,row);
                if(next!=fleet::Search::Step::row)return nullptr;
                if(!(row.parent==bay.garage))return error("garage changed",true);
                if(row.slot!=bay.slot)continue;
                if(row.item!=spec||!row.guid.valid()||before.find(row.guid))return error("bay conflict",true);
                newId=row.guid;serial=newId.words[3]^0x2ca462af;
                if(!valid(serial))return error("invalid registration",true);
                for(unsigned j=0;j<before.size;++j)if(before.cars[j].setup.serial()==serial)return error("serial in use",true);
                native.setup(newId.words,bay.slot,serial,key,bay.property);
                if(!valid(call(setItemData,{before.owner,U(&native.fit)})))return error("setup declined",true);
                stage=Fitting;log("new vehicle identified");return nullptr;
            }
            return error("garage overflow",true);
        }
        if(stage==Fitting){
            fleet::Vehicle v;
            if(!singleNew(v))return nullptr;
            titles::Ledger book;
            const auto now=bank::balance();
            if(now<0||!session::snapshot(book))return nullptr;
            receipt=titles::identity(v,total);
            if(now!=balance||
               (car->memberPrice&&!book.history.premium())||car->total(book.history.premium())!=total||
               !book.accept(receipt))return error("receipt invalid",true);
            previousSpend=book.history.spend-unsigned(total);
            stage=Debit;log("bay verified before payment");
            if(call(0x56495345424b4442,{U(total)})!=unsigned(total))return error("debit declined",true);
            until=elapsed+4;return nullptr;
        }
        const auto now=bank::balance();
        if(now<0||now==balance)return nullptr;
        if(now!=balance-total)return error("payment amount unconfirmed",true);
        fleet::Vehicle v;
        if(!singleNew(v))return nullptr;
        if(!session::change(receipt,true,epoch))return error("receipt unconfirmed",true);
        reached=carma::crossed(previousSpend,previousSpend+unsigned(total));
        log("paid once and recorded");stage=Idle;
        return "Parked. Pick up in person or request through Scooter Bros.";
    }
};
}
