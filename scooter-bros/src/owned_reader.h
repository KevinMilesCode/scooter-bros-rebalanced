#pragma once
#include "ownership.h"

namespace fleet {
struct Reader {
    // Native output lives only for this call. Keep copies of the small value
    // records, never the engine's pointer or its mutable inventory storage.
    struct alignas(16) Key { Guid value; Word scratch[12]{}; };
    struct alignas(16) Item { Row value; Word scratch[54]{}; };
    static_assert(sizeof(Key)==64&&sizeof(Item)==256);
    Word current(){
        auto ped=invoke(0x6471F11FF69D8A77,{});
        if(!ped.ok||!ped.data.valid())return 0;
        auto a=get(0x5C09919CEC2DCB5D,ped.data);
        Word id=Word(a.data.a);
        if(!a.ok||!id||id==UINT32_MAX)return 0;
        return invoke(0x966C9177B27F5C85,{id}).yes()?id:0;
    }
    Guid root(Word owner){
        Key parent{};
        Item result{};
        if(!owner||!invoke(0xE7A37576779202C1,{owner,U(&parent),0x48c58e62,0xa1212100,U(&result)}).yes())return {};
        return result.value.guid;
    }
    Search::Step child(Word owner,Guid id,unsigned i,Row& out){
        Key parent{id};
        Item result{};
        auto a=invoke(0xD4C7C4BB3265B7A0,{owner,U(&parent),i,U(&result)});
        if(!a.ok)return Search::Step::error;
        if(!a.yes())return Search::Step::end;
        out=result.value;return Search::Step::row;
    }
    bool setup(Word owner,Guid id,Setup& config){
        Key key{id};
        auto a=invoke(0x4FC0409EFDA5E4E0,{owner,U(&key)});
        auto addr=a.data.a;
        return a.ok&&addr>=65536&&addr<0x800000000000ull-sizeof config&&readTitle(addr,&config,sizeof config);
    }
};
struct Lookup {
    Search search{};
    Reader reader{};
    StorageCheck storage{};
    bool logged=false;
    void start(scooter::Identity id){
        logged=false;storage={};
        Word owner=reader.current();
        search.start(owner,reader.root(owner),id);
    }
    void poll(bool trace){
        if(logged){
            if(!trace||!search.unique()||storage.done)return;
            storage.advance(reader,reader.current());
            if(storage.done){
                char line[120];
                std::snprintf(line,sizeof line,"StorageV1 record=%u trunk=%s",search.selection.serial,
                    storage.state==Cargo::occupied?"occupied":storage.state==Cargo::empty?"empty":"unknown");
                perf.note(line);
            }
            return;
        }
        if(search.ongoing())search.advance(reader,reader.current());
        if(search.ongoing())return;
        logged=true;
        const auto& row=search.result;
        const auto good=search.unique();
        if(good)storage.start(row);
        if(!trace)return;
        char msg[280];
        std::snprintf(msg,sizeof msg,"OwnedV1 record=%u seen=%u valid=%d unique=%d location=%u flags=%08x candidate44=%u stop=%s candidates=%u match=%02x roster_ready=%d vehicles=%u consistent_place=%d",
            search.selection.serial,search.seen,int(search.finished&&!search.failed),int(good),
            good?unsigned(row.site):0,good?row.setup.fields[9]:0,good?row.setup.fields[11]:0,search.reason,search.comparisons,search.matchBits,
            int(search.roster.ready()),search.roster.size,int(good&&row.validPlace()));
        perf.note(msg);
    }
};
}
