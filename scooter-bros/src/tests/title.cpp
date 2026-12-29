#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "pengvin_mod.h"

pengvin_host_api_t host{};
const pengvin_host_api_t* api=&host;
#include "session.h"

struct SaveHost {
    static constexpr uint64_t handle=37;
    using Blob=std::vector<uint8_t>;
    std::map<std::string,Blob> slots;
    pengvin_save_watcher_t watcher{};
    unsigned writes=0,erases=0;
    bool rejectWrite=false,rejectErase=false,readFailed=false;
    struct Work {
        SaveHost& host;
        std::string slot;
        bool touches=true,pending=false,erase=false;
        Blob staged{};
    };

    static std::string asString(pengvin_utf8_t name){return {reinterpret_cast<const char*>(name.data),name.len};}
    static uint64_t watch(uintptr_t ctx,const pengvin_save_watcher_t* watcher,uintptr_t user){
        assert(user==0&&watcher&&watcher->size==sizeof(*watcher));
        reinterpret_cast<SaveHost*>(ctx)->watcher=*watcher;
        return handle;
    }
    static bool unwatch(uintptr_t ctx,uint64_t id){
        assert(id==handle);
        reinterpret_cast<SaveHost*>(ctx)->watcher={};
        return true;
    }
    static int64_t read(uintptr_t ctx,pengvin_utf8_t name,uint8_t* out,size_t cap){
        assert(asString(name)=="suncoast-titles-v1");
        auto& work=*reinterpret_cast<Work*>(ctx);
        if(work.host.readFailed)return PENGVIN_SAVE_FAILED;
        const auto it=work.host.slots.find(work.slot);
        if(it==work.host.slots.end())return PENGVIN_SAVE_ABSENT;
        const size_t size=it->second.size();
        if(out&&cap&&size)std::memcpy(out,it->second.data(),std::min(cap,size));
        return size;
    }
    static bool write(uintptr_t ctx,pengvin_utf8_t name,const uint8_t* data,size_t len){
        assert(asString(name)=="suncoast-titles-v1"&&len==sizeof(titles::Ledger));
        auto& work=*reinterpret_cast<Work*>(ctx);
        ++work.host.writes;
        if(work.host.rejectWrite)return false;
        work.staged.assign(data,data+len);
        work.pending=true;
        return true;
    }
    static bool erase(uintptr_t ctx,pengvin_utf8_t name){
        assert(asString(name)=="suncoast-titles-v1");
        auto& work=*reinterpret_cast<Work*>(ctx);
        ++work.host.erases;
        if(work.host.rejectErase)return false;
        work.pending=work.erase=true;
        return true;
    }
    static bool touches(uintptr_t ctx,pengvin_utf8_t name){
        assert(asString(name)=="Save Game Data");
        return reinterpret_cast<Work*>(ctx)->touches;
    }
    void attach(){
        host.saves={reinterpret_cast<uintptr_t>(this),watch,unwatch,nullptr};
        session::install();
        assert(session::handle==handle&&watcher.on_read&&watcher.on_write);
    }
    static pengvin_utf8_t name(const std::string& slot){
        return {reinterpret_cast<const uint8_t*>(slot.data()),slot.size()};
    }
    static pengvin_save_blobs_t blobs(Work& work){
        return {reinterpret_cast<uintptr_t>(&work),read,write,erase,touches};
    }
    void load(std::string slot,bool story=true,bool hasReader=true){
        Work work{*this,slot,story};
        auto b=blobs(work);
        if(!hasReader)b.read=nullptr;
        if(watcher.on_read_begins)watcher.on_read_begins(0,name(slot));
        watcher.on_read(0,name(slot),&b);
    }
    void save(std::string slot,bool story=true,bool accepted=true,bool canErase=true){
        Work work{*this,slot,story};
        auto b=blobs(work);
        if(!canErase)b.erase=nullptr;
        watcher.on_write(0,name(slot),&b);
        if(accepted&&work.pending){
            if(work.erase)slots.erase(slot);
            else slots[slot]=work.staged;
        }
        if(watcher.on_write_done)watcher.on_write_done(0,name(slot),accepted);
    }
    void seed(const std::string& slot,const titles::Ledger& ledger){
        const auto* bytes=reinterpret_cast<const uint8_t*>(&ledger);
        slots[slot]={bytes,bytes+sizeof ledger};
    }
};

titles::Record record(unsigned n,unsigned price){
    return {{0x80000000u,17,1000+n,2000+n},0x5013u+n,3000+n,4000+n,price};
}
titles::Ledger snapshot(unsigned count){
    titles::Ledger out;
    assert(session::snapshot(out)&&out.count==count&&out.valid());
    return out;
}
void apply(){session::applied=session::epoch.load();}

int main(int argc,char** argv){
    SaveHost fake;
    fake.attach();
    titles::Ledger ledger{};
    auto a=record(1,12500),b=record(2,29000);
    assert(!session::snapshot(ledger));
    assert(ledger.valid()&&ledger.accept(a)&&ledger.accept(b)&&ledger.valid());
    assert(ledger.index(a)==0&&ledger.index(b)==1);
    for(unsigned i=0;i<3;i++){
        auto collision=record(3,10000);
        if(i==0)std::memcpy(collision.guid,a.guid,sizeof a.guid);
        if(i==1)collision.serial=a.serial;
        if(i==2)collision.key=a.key;
        assert(!ledger.accept(collision)&&!ledger.erase(collision));
    }
    titles::Ledger loyalty{};
    auto first=record(20,20000),duplicate=record(21,50000),two=record(22,929999),three=record(23,1);
    duplicate.item=first.item;
    assert(loyalty.accept(first)&&loyalty.accept(duplicate)&&loyalty.history.spend==70000);
    auto legacy=loyalty;legacy.version=1;legacy.history={};
    assert(legacy.decode(3088)&&legacy.history.spend==70000);
    assert(!legacy.decode(3088));
    assert(loyalty.erase(first)&&loyalty.erase(duplicate)&&loyalty.history.spend==70000);
    assert(loyalty.accept(two)&&!loyalty.history.premium()&&loyalty.history.remaining()==1);
    assert(!loyalty.accept(two)&&loyalty.history.remaining()==1);
    assert(loyalty.accept(three)&&loyalty.history.premium()&&loyalty.valid());
    assert(loyalty.erase(three)&&loyalty.history.premium());
    auto broken=loyalty;broken.history.spend=90;assert(!broken.valid());
    titles::Ledger single;
    assert(single.accept(record(97,1650000))&&single.history.premium());
    using M=carma::Milestone;
    assert(carma::crossed(499999,500000)==M::halfway&&carma::crossed(0,999999)==M::halfway);
    assert(carma::crossed(500000,999999)==M::none&&carma::crossed(1000000,2000000)==M::none);
    assert(carma::crossed(999999,1000000)==M::premium&&carma::crossed(0,1650000)==M::premium);
    assert(!carma::message(M::none)&&std::strstr(carma::message(M::premium),"15%"));
    assert(carma::crossed(500000,500000)==M::none&&carma::crossed(1000001,0)==M::none);
    auto bad=record(3,0);
    assert(!ledger.accept(bad));
    auto modified=a;
    modified.item+=1;
    assert(!ledger.erase(modified)&&ledger.index(modified)==-1);
    assert(titles::offer(12500,250)==8500&&titles::offer(7,0)==5);
    assert(!titles::offer(12500,10000)&&!titles::offer(-1,0)&&!titles::offer(100000001,0)&&!titles::offer(100,-1));
    titles::Ledger full{};
    for(unsigned i=0;i<titles::maximum;i++)assert(full.accept(record(100+i,5000)));
    assert(full.valid()&&!full.accept(record(999,5000)));
    assert(full.erase(record(100,4000))&&full.valid()&&full.count==titles::maximum-1);

    fake.load("Player");
    fake.load("SARC00k1");
    fake.load("SARC0000",false);
    assert(session::epoch.load()==0);
    fake.load("SARC0001");
    assert(session::epoch.load()==1&&session::stale()&&!session::snapshot(ledger));
    apply();
    assert(snapshot(0).valid());
    if(argc==2&&std::string(argv[1])=="--check-commit-rejection"){
        assert(session::change(a,true,1));
        fake.save("SARC0001",true,false);
        assert(!fake.slots.count("SARC0001"));
        if(session::snapshot(ledger)){
            std::cerr<<"Host rejected the save after staging, but the session still exposes the ledger\n";
            return 1;
        }
        return 0;
    }

    fake.save("SARC0002");
    assert(fake.writes==0&&fake.erases==0);
    assert(session::change(a,true,1));
    assert(!session::change(a,true,1));
    fake.save("SARC0001",false);
    assert(fake.writes==0);
    fake.save("SARC0001");
    const auto older=fake.slots.at("SARC0001");
    assert(older.size()==sizeof ledger);
    assert(session::change(b,true,1));
    fake.save("SARC0001");
    const auto newer=fake.slots.at("SARC0001");
    assert(newer!=older);
    assert(session::change(a,false,1));
    snapshot(1);
    fake.load("SARC0001"); // Replay a committed snapshot after an unrelated in-memory change.
    assert(session::stale()&&!session::change(b,false,1));
    apply();
    assert(snapshot(2).index(a)==0);
    assert(!session::change(a,false,1));

    fake.slots["SARC0002"]=older;
    fake.load("SARC0002");
    apply();
    assert(snapshot(1).index(a)==0&&snapshot(1).index(b)==-1);
    fake.save("SARC0001");
    assert(fake.slots.at("SARC0001")==older);
    fake.load("SARC0003"); // An older unmodded save replaces a newer modded slot.
    apply();
    assert(snapshot(0).valid());
    fake.save("SARC0001");
    assert(!fake.slots.count("SARC0001")&&fake.erases==1);
    fake.slots["SARC0001"]=newer;
    fake.save("SARC0001",true,true,false);
    fake.load("SARC0001");
    apply();
    assert(snapshot(0).valid());

    auto corrupt=ledger;
    assert(corrupt.count==2);
    corrupt.entries[1].key=corrupt.entries[0].key;
    fake.seed("SARC0004",corrupt);
    fake.load("SARC0004");
    apply();
    assert(!session::snapshot(ledger)&&!session::change(a,true,session::epoch.load()));
    fake.save("SARC0002");
    assert(fake.slots.at("SARC0002")==older);
    fake.slots["SARC0004"]={0,1,2};
    fake.load("SARC0004");
    apply();
    assert(!session::snapshot(ledger));
    fake.load("SARC0004",true,false);
    apply();
    assert(!session::snapshot(ledger));
    fake.readFailed=true;
    fake.load("SARC0002");
    apply();
    assert(!session::snapshot(ledger));
    fake.readFailed=false;

    fake.load("SARC0002");
    apply();
    assert(snapshot(1).index(a)==0);
    fake.rejectWrite=true;
    fake.save("SARC0002");
    assert(!session::snapshot(ledger)&&fake.slots.at("SARC0002")==older);
    fake.rejectWrite=false;
    fake.save("SARC0002",false);
    assert(!session::snapshot(ledger));
    fake.save("SARC0002",true,false);
    assert(!session::snapshot(ledger)&&fake.slots.at("SARC0002")==older);
    fake.save("SARC0002");
    assert(snapshot(1).index(a)==0&&fake.slots.at("SARC0002")==older);
    fake.load("SARC0005");
    apply();
    assert(snapshot(0).valid());
    fake.rejectErase=true;
    fake.save("SARC0002");
    assert(!session::snapshot(ledger)&&fake.slots.at("SARC0002")==older);
    fake.rejectErase=false;
    fake.load("SARC0002");
    apply();
    snapshot(1);
    fake.load("SARC0070");apply();
    auto epoch=session::epoch.load();
    for(auto car:{first,duplicate,two,three}){
        assert(session::change(car,true,epoch)&&session::change(car,false,epoch));
    }
    fake.save("SARC0070");
    fake.load("SARC0071");apply();
    assert(!snapshot(0).history.spend);
    fake.load("SARC0070");apply();
    assert(snapshot(0).history.premium());
    fake.load("SARC0080");apply();
    fake.save("SARC0080",true,false);
    assert(!session::snapshot(ledger));
    fake.save("SARC0080");
    assert(!fake.slots.count("SARC0080")&&snapshot(0).history.spend==0);
    session::stop();
    assert(!session::snapshot(ledger));
    std::cout<<"Title fixtures, callback filtering, replay, slot replacement, malformed blobs and staging rejection passed\n";
}
