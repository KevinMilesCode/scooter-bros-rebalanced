#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iostream>

using U=uint64_t;
struct Ref {
    U a=0,b=0;
    bool valid() const { return (a||b)&&a!=UINT64_MAX; }
    bool operator==(Ref other) const { return a==other.a&&b==other.b; }
};
struct Answer {
    Ref data{};
    bool ok=false;
    bool yes() const { return ok&&(data.a&255); }
};
namespace session {
std::atomic<U> epoch{};
U applied=0,handle=1;
bool stale() { return applied!=epoch.load(); }
}
bool onThread=true;
struct Host {
    struct Natives { bool on_script_thread() const { return onThread; } } natives;
} host;
Host* api=&host;
namespace fleet {
struct Guid {
    uint32_t words[4]{};
    bool valid() const { return words[0]==0x80000000&&(words[1]||words[2]||words[3]); }
    bool operator==(const Guid& other) const { return !std::memcmp(words,other.words,sizeof words); }
};
struct Row { Guid guid; uint32_t item=0; Guid parent; uint32_t slot=0; };
struct Vehicle { uint32_t inventory=0; Row row{}; };
struct Search { enum class Step {end,row,error}; };
struct Reader {
    struct Key { Guid value; uint32_t scratch[12]{}; };
    struct Item { Row value; uint32_t scratch[54]{}; };
    uint32_t current();
    Search::Step child(uint32_t,Guid,unsigned,Row&);
};
}
namespace registry {
constexpr U getItem=0x3B546F7668FF1710ULL;
struct Attachments { static constexpr unsigned limit=96; };
}
namespace delivery {
constexpr U hooks[]={0x14E5F2782BB15189ULL,0x0BD67FB8D7739376ULL,0x0C9944B00BBAAA5BULL};
U handles[]={1,2,3};
}
constexpr uint32_t owner=0xc0000003;
struct VehicleLink {
    uint32_t inventory=0,high=0,low=0,kind=0,group=0;
    bool matches(uint32_t expected,const uint32_t* guid) const {
        return inventory==expected&&inventory&&guid[0]==kind&&guid[1]==group&&guid[2]==high&&guid[3]==low;
    }
    static VehicleLink inspectLink(Ref);
};
VehicleLink link{};
struct Car { Ref car{}; U model=0; uint32_t owner=0; };
fleet::Row owned{{{0x80000000,1,2,3}},0xd5f56270,{{0x80000000,1,2,20}},12};
fleet::Row kit{{{0x80000000,1,2,4}},0xb4afce1f,owned.guid,0x73dbb457};
fleet::Row attached[2]{kit,kit};
unsigned childCount=1;
unsigned reads=0,lookupEpochChange=0;
bool childError=false,readKit=true,changedKit=false;
uint32_t equipped=1,quantity=1;
U liveModel=0xc63881012176a9d4ULL;
uint32_t variant=0xa5e5bbfd;
bool exists=true,entityReads=true;

VehicleLink VehicleLink::inspectLink(Ref) { return link; }
uint32_t fleet::Reader::current() { return owner; }
fleet::Search::Step fleet::Reader::child(uint32_t inventory,Guid id,unsigned i,Row& result){
    ++reads;
    assert(inventory==owner&&id==owned.guid);
    if(childError)return Search::Step::error;
    if(i>=childCount)return Search::Step::end;
    result=attached[i];
    return Search::Step::row;
}
Answer invoke(U hash,std::initializer_list<U> args){
    ++reads;
    assert(hash==registry::getItem&&args.size()==4&&args.begin()[0]==owner);
    const auto* id=reinterpret_cast<const fleet::Reader::Key*>(args.begin()[1]);
    auto* item=reinterpret_cast<fleet::Reader::Item*>(args.begin()[2]);
    if(id->value==owned.guid){
        item->value=owned;
        item->scratch[2]=1;
        return {{1,0},true};
    }
    if(!(id->value==kit.guid)||!readKit)return {{},false};
    item->value=kit;
    if(changedKit)item->value.slot=777;
    item->scratch[0]=equipped;
    item->scratch[2]=quantity;
    if(lookupEpochChange)++session::epoch;
    return {{1,0},true};
}
Answer get(U hash,Ref ref){
    assert(ref.valid());
    if(!entityReads)return {};
    switch(hash){
        case 0xD1F0E9882BD42914ULL: return {{exists,0},true};
        case 0x6DEF2C9A2589560CULL: return {{liveModel,0},true};
        case 0xDE8970004F3DF5DEULL: return {{variant,0},true};
    }
    assert(false);
    return {};
}

#include "dealer_exceptions.h"

int main(){
    using dealer::Grant;
    fleet::Vehicle vehicle{owner,owned};
    auto other=vehicle;
    other.row.item=0x1020a4ccu;
    assert(dealer::grant(other)==Grant::None&&reads==0);
    assert(dealer::grant(vehicle)==Grant::Ganado);
    equipped=0;
    assert(dealer::grant(vehicle)==Grant::None);
    equipped=2;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    equipped=1;
    quantity=2;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    quantity=1;
    childCount=0;
    assert(dealer::grant(vehicle)==Grant::None);
    childCount=2;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    childCount=1;
    attached[0].parent=kit.guid;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    attached[0]=kit;
    attached[0].item=0xa3u;
    assert(dealer::grant(vehicle)==Grant::None);
    attached[0]=kit;
    changedKit=true;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    changedKit=false;
    readKit=false;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    readKit=true;
    childError=true;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    childError=false;
    lookupEpochChange=1;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    lookupEpochChange=0;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    session::applied=session::epoch.load();
    onThread=false;
    assert(dealer::grant(vehicle)==Grant::Unknown);
    onThread=true;

    const Car ganado{{12,34},0x65a46d35b8a9cfadULL,owner};
    assert(dealer::liveGrant(ganado)==Grant::Unknown);
    link={owner,2,3,0x80000000,1};
    assert(dealer::liveGrant(ganado)==Grant::Ganado);

    const Car enduro{{456,789},0xc63881012176a9d4ULL,owner};
    U forced[]{456,789,0x352556dc,0x33a36a69,1};
    const U success[]{1,0},failure[]{0,0};
    auto observe=[&](const U* outcome=static_cast<const U*>(nullptr)){
        dealer::observeGrant(39,delivery::hooks[1],forced,5,outcome?outcome:success);
    };
    observe();
    assert(dealer::liveGrant(enduro)==Grant::Unknown);
    dealer::watchGrants(true);
    assert(dealer::liveGrant(enduro)==Grant::None);
    observe(failure);
    assert(dealer::liveGrant(enduro)==Grant::None);
    forced[2]=100;
    observe();
    assert(dealer::liveGrant(enduro)==Grant::None);
    forced[2]=0x352556dc;
    forced[3]=77;
    observe();
    assert(dealer::liveGrant(enduro)==Grant::None);
    forced[3]=0x33a36a69;
    observe();
    assert(dealer::liveGrant(enduro)==Grant::Enduro);
    auto otherEnduro=enduro;
    ++otherEnduro.car.b;
    assert(dealer::liveGrant(otherEnduro)==Grant::None);
    variant=0xbcu;
    assert(dealer::liveGrant(enduro)==Grant::None);
    variant=0xa5e5bbfd;
    exists=false;
    assert(dealer::liveGrant(enduro)==Grant::Unknown);
    exists=true;
    forced[2]=100;
    observe();
    assert(dealer::liveGrant(enduro)==Grant::None);
    forced[2]=0x352556dc;
    observe();
    dealer::observeGrant(38,delivery::hooks[0],forced,4,success);
    assert(dealer::liveGrant(enduro)==Grant::None);
    observe();
    dealer::watchGrants(false);
    dealer::watchGrants(true);
    assert(dealer::liveGrant(enduro)==Grant::None);
    observe();
    dealer::resetGrants(); // First reset in the current epoch retains a pending load.
    assert(dealer::liveGrant(enduro)==Grant::Enduro);
    dealer::resetGrants();
    assert(dealer::liveGrant(enduro)==Grant::None);
    observe();
    ++session::epoch;
    assert(dealer::liveGrant(enduro)==Grant::Unknown);
    observe();
    dealer::resetGrants();
    dealer::resetGrants();
    session::applied=session::epoch.load();
    dealer::resetGrants();
    assert(dealer::liveGrant(enduro)==Grant::Enduro);
    delivery::handles[1]=0;
    assert(dealer::liveGrant(enduro)==Grant::Unknown);
    std::cout<<"Ganado attachment, Enduro full reference, and session-boundary checks passed\n";
}
