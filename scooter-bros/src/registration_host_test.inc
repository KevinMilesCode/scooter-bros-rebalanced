// Exercise the same callbacks and transient order that run inside PengVIn.
namespace registrationTests {
using U=uint64_t;
struct Ref {
    U a=0,b=0;
    bool valid()const{return a&&b;}
    bool operator==(const Ref& other)const{return a==other.a&&b==other.b;}
};
namespace session {bool staleFlag=false;bool stale(){return staleFlag;}}
namespace purchase {U handles[2]={1,1};}
double elapsed=0;
constexpr uint32_t enabled=1,standardRegistration=2;
bool control=true,mission=false;
bool freeRoam(){return !mission;}
struct {void note(const char*){}} perf;
pengvin_host_api_t host{};
const auto* api=&host;
constexpr uintptr_t image=0x140000000,objects=0x200000000;
uint8_t memory[4096]{};
template<class T> void store(size_t off,T v){assert(off+sizeof v<=sizeof memory);std::memcpy(memory+off,&v,sizeof v);}
template<class T> T load(size_t off){T v{};std::memcpy(&v,memory+off,sizeof v);return v;}
bool readTitle(uintptr_t ptr,void* out,size_t size){
    if(ptr==image+stockdb::indexRva&&size==8){std::memcpy(out,&objects,8);return true;}
    if(ptr==image+0xab3cd80&&size==4){std::memset(out,255,4);return true;}
    if(ptr<objects||size>sizeof memory||ptr-objects>sizeof memory-size)return false;
    std::memcpy(out,memory+ptr-objects,size);return true;
}
#include "registration_shop.h"
void run(){
    using namespace registration;
    host.title_base=image;
    host.memory.write=[](Ptr ptr,const uint8_t* src,size_t size){
        assert(size==4&&(ptr==objects+0x384||ptr==objects+0x52c));
        std::memcpy(memory+(ptr-objects),src,size);return true;
    };
    host.config.get_bool=[](uintptr_t,uint32_t key){return key==enabled||control;};
    standardFee::kitHandle=1;
    auto& s=standardFee::state;
    auto e=find(0xa3c0b63c);
    store(48,objects+0x100);store(56,uint16_t(2));
    stockdb::Item baseRow{},special{};
    baseRow.key=e->base;baseRow.count=1;baseRow.costs=objects+0x200;
    special.key=e->item;special.count=1;special.costs=objects+0x280;
    store(0x100,baseRow);store(0x128,special);
    stockdb::Cost fee{};
    fee.kind=stockdb::registration;fee.units=1;fee.category=stockdb::type;
    fee.count=fee.capacity=1;fee.parts=objects+0x300;store(0x200,fee);
    store(0x300,stockdb::Part{stockdb::dollar,31650});
    fee.kind=stockdb::buy;fee.parts=objects+0x380;store(0x280,fee);
    store(0x380,stockdb::Part{stockdb::dollar,9500});
    store(0x400,Cost{stockdb::buy,1,stockdb::type,0,objects+0x500,0});
    store(0x500,Array{image+0xabc4750,1,1,8,0,0x41,objects+0xa00});
    store(0xa10,0xa931dda3c66227dcULL);
    store(0x528,stockdb::Part{stockdb::dollar,9500});
    U car[]={0x123,0x456},kit=e->kit,query[]={e->item,1,objects+0x400,0,1,0},result=1;
    auto sample=[&]{
        elapsed+=1;s.tick();s.kit(car,&kit,2);s.quote(query,6,&result);
        return load<Id>(0x52c);
    };
    mission=true;assert(sample()==9500);mission=false;
    control=false;assert(sample()==9500);control=true;
    session::staleFlag=true;assert(sample()==9500);session::staleFlag=false;
    ++kit;assert(sample()==9500);--kit;
    assert(sample()==31650&&load<Id>(0x384)==9500);
    Order order{};order.type=objects+0x900;store(0x910,0xf6d4fcb9b1a6f05fULL);order.kind=0x05a6c39d;order.base=e->base;
    order.units=1;order.charge=included;order.attachments=objects+0x700;
    store(0x600,order);store(0x700,Array{image+0xabc4750,1,1,8,1,10,0x1891d3b50});
    store(0x728,objects+0x800);
    Attachment att{};att.type=0x1891d3b50;att.sku=e->item;att.units=1;att.slot=0x655ed677;
    att.charge=stockdb::buy;store(0x800,att);
    U args[]={0xc0000003,objects+0x600};
    ++car[1];s.kit(car,&kit,2);
    assert(!s.commit(args,2,&result)&&load<Id>(0x384)==9500);
    --car[1];s.kit(car,&kit,2);
    assert(!s.commit(args,2,&result)&&load<Id>(0x384)==31650);
    assert(load<Id>(0x304)==31650&&load<Id>(0x61c)==included&&load<Id>(0x820)==stockdb::buy);
    s.restore();s.restore();
    assert(load<Id>(0x384)==9500&&!s.pending&&!s.quoted);
    assert(!s.commit(args,2,&result)&&load<Id>(0x384)==9500);
    puts("PASS  native registration quote and bounded fee, mission, off, save load, vehicle change, single use and restore");
}
}
