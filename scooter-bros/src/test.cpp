#include "pengvin_mod.h"
#include <cassert>
#include <cstring>
#include "quote.h"
#include "invoice.h"
#include "stored.h"
#include "stock.h"
#include "registration.h"
#include "joey_arrival.h"
#include <cstdio>
#include <dlfcn.h>
#include <string>
#include <limits>

namespace {
bool active=true, script=true, timing=true;
bool logOn=false,replacement=true,shopActive=true,saleOptIn=false;
std::string screen;
uint32_t viewportW=1920,viewportH=1080;
unsigned dimmed=0,docked=0,blockedDown=0,blockedTabSwitch=0,blockedCancel=0;
int samples=0;
uintptr_t base=0x10000000, arena=0x30000000, bytes=4096;
uint8_t data[4096]{};
template<class T> void put(size_t offset,T v){std::memcpy(data+offset,&v,sizeof v);}
bool drivingMock=false,readable=true;
bool membershipMock=false;
uint32_t chapterHash=0x12345678;
bool atCoastal=false,storyBusy=false;
int writeCount=0,failWrite=0;
bool writeMock(uintptr_t ptr,const uint8_t* src,size_t n){
    if(!readable||ptr<arena||n>bytes||ptr-arena>bytes-n)return false;
    assert((membershipMock&&n==12&&(ptr==arena+0xd08||ptr==arena+0xe08))||(n==4&&(ptr==arena+0xb88||ptr==arena+0xa18||ptr==arena+0xdec))||(n==4&&(ptr==arena+0xfc||ptr==arena+0x120||ptr==arena+0x150||
          ptr==arena+0x144||ptr==arena+0x14c||ptr==arena+0x838))||(n==8&&ptr==arena+0x504));
    ++writeCount;
    if(writeCount==failWrite)return false;
    std::memcpy(data+ptr-arena,src,n);return true;
}
int reads=0;bool wreckMode=false;uint32_t trunkOwner=0xc0000001;
bool shopMock(uintptr_t,uint8_t*,size_t);
bool deliveryMock=false,tempState=false,noTemp=false,wrongCar=false;
unsigned tempCopies=0,tempDeletes=0,tempApplies=0;
uint64_t copyFlags=0;
bool plateTest=false;
uint64_t plateBytes=0x42414447453132ULL,plateGlyphs=0x07060504;
uint64_t nearbyCount=0;
uint64_t nearbyRows[48]{};
unsigned nearbyCalls=0,nearbyReads=0;
bool wrongGroup=false,noLink=false;
float tempShell=0;
float shellDamage=46.077f;
bool readMock(uintptr_t p,uint8_t* out,size_t n){
    if(p==base+0x9e24d98&&n==8){uintptr_t manager=base+0x42000;std::memcpy(out,&manager,8);return true;}
    if(p==base+0x421c8&&n==4){std::memcpy(out,&chapterHash,4);return true;}
    if(membershipMock){
        if(p==base+0x7bc4468&&n==4){uint32_t one=1;std::memcpy(out,&one,4);return true;}
        if(p==base+0x7bc4470&&n==8){uint64_t a=arena+0xa40;std::memcpy(out,&a,8);return true;}
    }
    if(deliveryMock){
        using namespace stored;
        auto copy=[&](const auto& v){if(n!=sizeof v)return false;std::memcpy(out,&v,n);return true;};
        if(p==0x71000010)return copy(nearbyCount);
        if(p>=0x71000028&&p-0x71000028<sizeof nearbyRows&&n<=sizeof nearbyRows-(p-0x71000028)){
            assert(n<=12*16);++nearbyReads;
            std::memcpy(out,reinterpret_cast<uint8_t*>(nearbyRows)+(p-0x71000028),n);return true;
        }
        constexpr Ptr pool=0x60000000,entry=pool+128,map=pool+1024;
        constexpr uint8_t check[]={0x41,0xf6,0xc0,1,0x75,0x3b,0xa8,0x40,0x74,0x0a};
        if(p==base+0x57dfeaa)return copy(check);
        if(p==base+poolRva)return copy(Index{tempState?2u:1u,tempState?2u:1u,pool});
        if(p==pool){
            if(!tempState)return copy(entry);
            Ptr entries[]={entry,entry+256};return copy(entries);
        }
        if(p==entry+16)return copy(9u);
        if(tempState&&p==entry+272)return copy(1009u);
        if(p==entry||(tempState&&p==entry+256)){
            State row{};row.flags=row.kept=p==entry?0xffu:copyFlags;
            row.key=p==entry?9:1009;row.spec=123;
            row.damage={1,1,p==entry?map:map+256};return copy(row);
        }
        if(p==map||(tempState&&p==map+256)){
            Block b{};std::memset(b.control,255,16);b.control[1]=0x77;
            b.slot[1]={0x7570e9f7,p==map?shellDamage:tempShell};return copy(b);
        }
    }
    if(deliveryMock&&p==base+0x209c&&n==4){uint32_t id=19;std::memcpy(out,&id,4);return true;}
    if(deliveryMock&&p==base+0x4030&&n==24){uint32_t tie[]={trunkOwner,0,1,0x80000000u,4,0};std::memcpy(out,tie,n);return true;}
    if(plateTest||deliveryMock){
        auto bytesAt=[&](const void* source,size_t count){
            if(n!=count)return false;
            std::memcpy(out,source,n);return true;
        };
        constexpr uint8_t mod[]={0xb8,0x11,5,0,0,0x48,0x8d,0x15,0xd4,0x71,0xd5,5};
        constexpr uint8_t vis[]={0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,4,0};
        constexpr uint8_t find[]={0x48,0x83,0xe1,0xf0,0x48,0x8b,0x41,0x28};
        if(p==base+0x4e681d0)return bytesAt(mod,sizeof mod);
        if(p==base+0x4ec8c40)return bytesAt(vis,sizeof vis);
        if(p==base+0x37d880)return bytesAt(find,sizeof find);
        if(p==base+0x6508)return bytesAt(&plateBytes,8);
        if(p==base+0x7008||p==base+0x8088){uint64_t ptr=base+0x90a7;return bytesAt(&ptr,8);}
        if(p==base+0x8080)return bytesAt(&plateGlyphs,8);
    }
    if(drivingMock||wreckMode||deliveryMock||plateTest){
        constexpr uint8_t first[]={0x56,0x48,0x83,0xec,0x20,0xe8,0x76,0x22,0x70,0xff};
        constexpr uint8_t second[]={0xb8,0x11,0x05,0,0,0x48,0x8d,0x15,0x14,0x4f,0xae,0x05};
        if(p==base+0xd35050&&n==sizeof first){std::memcpy(out,first,n);return true;}
        if(p==base+0x50da490&&n==sizeof second){std::memcpy(out,second,n);return true;}
        if(p==base+0x109c&&n==4){uint32_t id=18;std::memcpy(out,&id,4);return true;}
        if(p==base+0x3030&&n==24){uint32_t tie[]={noLink?0u:trunkOwner,0,wrongGroup?91u:0u,0x80000000u,wreckMode?6u:(wrongCar?7u:4u),0};std::memcpy(out,tie,n);return true;}
    }
    if(p==base+0x098F84A8||p==base+0x09E40E38){
        if(!drivingMock)return false;
        *out=storyBusy;return true;
    }
    if(p==base+stockdb::indexRva||p>=0x40000000)return shopMock(p,out,n);
    ++reads;
    if(!readable) return false;
    if(p==base+0xab3cd80 && n==4){std::memset(out,255,n);return true;}
    if(p==base+0xabce178 && n==8) std::memcpy(out,&arena,n);
    else if(p==base+0xabce1b0 && n==8) std::memcpy(out,&bytes,n);
    else if(p>=arena && n<=bytes && p-arena<=bytes-n) std::memcpy(out,data+p-arena,n);
    else return false;
    return true;
}
int64_t cadence=250;
std::string messages;
std::string noticesShown;
std::string str(pengvin_utf8_t s) {return {reinterpret_cast<const char*>(s.data),s.len};}
}
#include "vise.h"
#include "fixture.h"
namespace {
unsigned invalid=0;uint32_t unitKey=0;
bool shopMock(uintptr_t p,uint8_t* out,size_t n){
    using namespace stockdb;
    auto set=[&](const auto& x){if(n!=sizeof x)return false;std::memcpy(out,&x,n);return true;};
    constexpr Ptr shop=0x40000000, rows=shop+128, costs=shop+512, price=shop+1024;
    if(p==base+indexRva)return set(shop);
    if(p==shop+48)return set(rows);
    if(p==shop+56)return set(uint16_t(3));
    if(p==rows&&n==4)return set(Id(1));
    if(p==rows+80){if(n==4)return set(UINT32_MAX);Item end{};end.key=UINT32_MAX;return set(end);}
    if(p==rows+40){
        Item i{};i.key=unitKey?unitKey:0x893f984bu;i.count=3;i.costs=costs;
        if(n==4)return set(i.key);
        if(invalid==1)i.count=200;
        if(invalid==2)i.costs=UINTPTR_MAX-7;
        return set(i);
    }
    if(p==costs){
        Cost c[3]{};
        c[0].kind=0x82f1e033;
        c[1].kind=buy;c[1].units=1;c[1].category=type;c[1].count=c[1].capacity=1;c[1].parts=price;
        c[2]=c[1];c[2].kind=0xf84593a4;c[2].parts=price+8;
        if(invalid==3)c[1].kind=c[2].kind;
        if(invalid==4)c[2].kind=buy;
        if(invalid==5)c[1].count=2;
        return set(c);
    }
    if(p==price&&!fixture::badModel)return set(Part{invalid==6?0:dollar,Id(unitKey?1:fixture::value)});
    if(p==price+8)return set(Part{dollar,1250});
    return false;
}
}
#include "scooter_focus.h"
static_assert(scooter::designation(0x072b3ff4)=='J'&&scooter::designation(0xd058819f)=='L');
static_assert(!scooter::designation(0)&&!scooter::designation(0xffffffffu));
#include "request.h"
namespace identity_tests {
using U=uint64_t;
#include "catalog.h"
#include "ownership.h"
void run(){
#include "owned_test.inc"
}
}
#include "stored.h"
namespace garageTests {
#include "stored_test.inc"
}
#include "registration_host_test.inc"
int main() {
    registrationTests::run();
#include "registration_test.inc"
    {
        using namespace joey;
        Arrival a{};
        const Point source{-2395,-5664,3},ped{-2392,-5784,4},under{-2392,-5784,-21},spot{-2427,-5721,3};
        a.begin(source,ped);
        assert(!a.sample(1,spot,ped)&&!a.sample(1.5,spot,ped));
        assert(!a.sample(2,under,ped)&&!a.sample(2.1,spot,ped)&&!a.sample(2.2,spot,ped));
        assert(a.sample(2.31,spot,ped)&&!a.sample(2.6,spot,ped));
        a.begin(source,ped);assert(!a.sample(1,under,ped)&&!a.sample(5.5,spot,ped)&&!a.tracking);
        a.begin(source,ped);assert(!a.sample(1,under,ped)&&!a.sample(1.4,spot,source)&&!a.tracking);
        a.begin(ped,ped);assert(!a.tracking);
        a.begin(source,ped);assert(!a.sample(1,under,ped)&&!a.sample(1.1,{},ped)&&!a.tracking);
        puts("PASS  Joey remote pickup requires a distinct verified staging and a stable parking spot");
    }
    garageTests::testPool();
    identity_tests::run();
    auto r=[](uintptr_t a,void* b,size_t n){return shopMock(a,(uint8_t*)b,n);};
    assert(stockdb::listPrice(base,0x893f984bu,r)==50000);
    assert(!stockdb::listPrice(base,0x893f984cu,r));
    bool estimated=false;
    assert(stockdb::listPrice(base,0x893f984cu,r,139000,&estimated)==139000&&estimated);
    assert(stockdb::listPrice(base,0x893f984bu,r,139000,&estimated)==50000&&!estimated);
    for(invalid=1;invalid<=6;++invalid)assert(!stockdb::listPrice(base,0x893f984bu,r,139000));
    invalid=0;
    puts("PASS  base purchase price only, missing key, bad pointer, invalid count, sale-only, duplicates and currency");
    auto so=dlopen("../libscooter_bros.so",RTLD_NOW|RTLD_LOCAL);
    assert(so);
    auto entry=reinterpret_cast<pengvin_mod_entry_fn>(dlsym(so,"pengvin_mod_entry"));
    assert(entry);
    pengvin_host_api_t h{};
    pengvin_mod_callbacks_t cb{};
    fixture::prepare(h);
    h.memory_ext.output_size=[](uintptr_t,uint32_t* w,uint32_t* height){*w=viewportW;*height=viewportH;};
    h.draw2d.rect=[](uintptr_t,float x,float y,float w,float height,uint32_t rgba){
        assert(x>=0&&y>=0&&x+w<=viewportW&&y+height<=viewportH);
        if(rgba==0x070a1096){assert(!x&&!y&&w==viewportW&&height==viewportH);++dimmed;}
        if(rgba==0x0e1917ff){
            if(y>viewportH*.7f){
                assert((chapterHash!=0x73c7b48e||atCoastal)&&x==0&&w==viewportW);
                return;
            }
            assert(x==0&&w>=viewportH*.44f&&y<viewportH*.78f&&std::abs(y+height-viewportH)<.001);
            ++docked;
        }
    };
    h.draw2d.text=[](uintptr_t,pengvin_utf8_t s,float x,float y,float scale,uint32_t,int32_t){
        assert(x>0&&x<viewportW&&y>0&&y<viewportH&&scale>0);
        screen+=str(s)+"\n";
    };
    h.size=sizeof h;
    cb.size=sizeof cb;
    h.abi_version=PENGVIN_MOD_ABI_VERSION;
    h.natives.on_script_thread=[](){return script;};
    h.log=[](uintptr_t,pengvin_log_level_t,pengvin_utf8_t s){messages+=str(s)+"\n";};
    h.toast=[](uintptr_t,pengvin_utf8_t s,uint32_t duration){
        assert(duration>0&&s.len>0);
        noticesShown+=str(s)+"\n";
    };
    h.config.register_bool=[](uintptr_t,pengvin_utf8_t key,pengvin_utf8_t,pengvin_utf8_t,bool v,
                              pengvin_config_bool_fn,uintptr_t)->uint32_t {
        if(str(key)=="allow_payment"){assert(!v);return 4;}
        if(str(key)=="replace_app")return 12;
        if(str(key)=="shop_repairs"){assert(v);return 13;}
        if(str(key)=="carma"){assert(v);return 16;}
        if(str(key)=="standard_registration"){assert(v);return 15;}
        if(str(key)=="condition_sales"){assert(!v);return 14;}
        if(str(key)=="estimates")return 5;
        assert(v);
        if(str(key)=="service_trace")return 11;
        if (str(key)=="enabled") return 1;
        assert(str(key)=="perf_log");
        return 2;
    };
    h.config.get_bool=[](uintptr_t,uint32_t k){return k==15?true:k==14?saleOptIn:k==13?shopActive:k==12?replacement:k==11?logOn:k==1?active:k==4?fixture::allow:timing;};
    h.config.register_int=[](uintptr_t,pengvin_utf8_t key,pengvin_utf8_t,pengvin_utf8_t,int64_t v,
                             int64_t lo,int64_t hi,int64_t step,pengvin_config_int_fn,uintptr_t)->uint32_t {
        if(str(key)=="plate_chance"){assert(v==5);return 17;}
        if(str(key)=="trial_stock")return 6;
        assert(str(key)=="sample_ms" && lo<=v && hi>=v && step>0);
        return 3;
    };
    h.config.get_int=[](uintptr_t,uint32_t k){if(k==6)return int64_t(50000);assert(k==3);++samples;return cadence;};
    assert(!entry(nullptr,&cb) && !entry(&h,&cb));
    h.title_base=base; h.title_image_size=0xb000000;
    h.memory.read=readMock;h.memory.write=writeMock;
    assert(!entry(&h,&cb));
    h.title_timestamp=1794606036;
    h.abi_version=0; assert(!entry(&h,&cb));
    h.abi_version=PENGVIN_MOD_ABI_VERSION;
    assert(entry(&h,&cb) && cb.tick && cb.shutdown);
    cb.tick(0,1,0.125,false);
    cb.tick(0,2,std::numeric_limits<double>::quiet_NaN(),true);
    script=false; cb.tick(0,3,0.125,true); script=true;
    active=false; cb.tick(0,4,0.125,true); active=true;
    assert(!samples && !reads);
    cb.tick(0,5,0.125,true); cb.tick(0,6,0.125,true); assert(samples==1);
    cadence=500;
    for (int i=7;i<=10;++i) cb.tick(0,i,0.125,true);
    assert(samples==2);
    for (int i=11;i<=90;++i) cb.tick(0,i,0.125,true);
    cb.shutdown(0);
    assert(messages.find("PerfV1 periodic")!=std::string::npos);
    assert(messages.find("PerfV1 session")!=std::string::npos);
    messages.clear(); timing=false;
    for (int i=0;i<100;++i) cb.tick(0,i,0.125,true);
    cb.shutdown(0); assert(messages.find("PerfV1")==std::string::npos);
    assert(entry(&h,&cb));
    messages.clear();
    put(8,1u); put(12,0xbb08193cu);
    put(0xc0,arena+0x400); put(0x410,2u);
    put(0xd0,7u); put(0xe8,uint64_t(555)); put(0x104,9u);
    put(0x180,arena+0x200); put(0x188,arena+0x300);
    put(0x208,1u); put(0x20c,0xc44a10d7u);
    put(0x308,1u); put(0x30c,0xbb08193cu); put(0x310,0xb05c3242u);
    auto step=[&](){cb.tick(0,111,0.5,true);fixture::inside=true;fixture::dispatch(nullptr,.5);fixture::inside=false;};
    step(); assert(messages.find("page=list")!=std::string::npos);
    messages.clear(); step(); assert(messages.empty());
    logOn=true;step();assert(messages.find("PremiumV1 sample=1")!=std::string::npos);
    messages.clear();step();assert(messages.empty());
    put(0x128,1u);step();assert(messages.find("128=1")!=std::string::npos);
    messages.clear();put(0x128,0u);step();assert(messages.find("sample=3")!=std::string::npos);
    assert(fixture::charges==0);
    put(0x118,3u); step(); assert(messages.find("unavailable")!=std::string::npos);
    fixture::paintFails=true; // Stock request tracing with no custom screen available.
    put(0x310,0x3d4d7e7bu); step(); assert(messages.find("page=service")!=std::string::npos);
    put(0xd0,8u); step(); assert(messages.find("record=8")!=std::string::npos);
    messages.clear(); readable=false; step(); step(); assert(messages=="FocusV1 heap unavailable\n");
    readable=true; step(); assert(messages.find("page=service")!=std::string::npos);
    fixture::driving=true;
    put(0xe8,uint64_t(0x01A1AE9AB2380F78ULL));
    logOn=false;step();
    put(0x15c,100u);put(0x160,125u);put(0x164,450u);put(0x168,12500u);put(0x16c,100u);
    put(0x14c,1u);put(0x124,99u);put(0x128,1u);
    put(0x614,8u);put(0x620,9u);put(0x62c,345u);
    put(0,arena+0x780);put(0x798,0xbb08193cu);put(0x7b8,arena+0x820);
    put(0x7f0,uint16_t(400));put(0x7f6,uint16_t(1));
    put(0x828,0x33333333u);put(0x82c,0x120u);put(0x834,uint16_t(4));
    screen.clear();messages.clear();logOn=true;step();
    assert(messages.find("120/4=33333333")!=std::string::npos);
    assert(messages.find("unique=1 location=1")!=std::string::npos);
    assert(messages.find("candidate44=345")!=std::string::npos);
    assert(messages.find("PremiumV1 sample=1")!=std::string::npos);
    assert(screen.empty()&&messages.find("list_price=50000")!=std::string::npos);
    assert(messages.find("dollar_equivalent=101")!=std::string::npos);
    messages.clear();put(0xfc,295u);put(0x120,295u);step();
    assert(messages.find("RequestV1")==std::string::npos);
    auto& field=fixture::watch[5];
    for(uint64_t q:{arena+0x104,arena+0x120,arena+0x150,arena+0x150,arena+0x800})field.post(5,field.hash,&q,1,nullptr);
    put(0x150,295u);step();
    assert(messages.find("offsets 120 150\n")!=std::string::npos);
    assert(messages.find("dollar_equivalent=396")!=std::string::npos);
    assert(fixture::charges==0&&screen.empty());
    auto& peek=fixture::watch[4];
    uint64_t args[]={0xc44a10d7,arena+0x500},ok=1;
    put(0x500,0xb841988cu);put(0x504,2u);put(0x508,0xabcdef12u);
    auto selectEvent=[&](){peek.post(4,peek.hash,args,2,&ok);};
    messages.clear();args[0]=1;selectEvent();args[0]=0xc44a10d7;ok=0;selectEvent();ok=1;
    put(0x500,0u);selectEvent();step();assert(messages.find("SelectV1")==std::string::npos);
    put(0x500,0xb841988cu);selectEvent();selectEvent();step();
    assert(messages.find("previous_page=3d4d7e7b record=8 row=2 parameter=abcdef12")!=std::string::npos);
    assert(messages.find("SelectV1")==messages.rfind("SelectV1"));
    messages.clear();
    put(0x500,0x984750e7u);put(0x504,1u);put(0x508,1u);selectEvent();step();
    assert(messages.find("service_row=1")!=std::string::npos&&messages.find("SelectV1")==std::string::npos);
    put(0x500,0xb841988cu);
    put(0x508,0x728e4b44u);selectEvent();step();fixture::balance-=10;step();
    assert(messages.find("ReceiptV1")==std::string::npos);
    put(0x508,0x07d79629u);selectEvent();step();step();
    fixture::balance-=396;step();step();
    assert(messages.find("quoted_equivalent=396 observed_decrease=396")!=std::string::npos);
    assert(messages.find("ReceiptV1")==messages.rfind("ReceiptV1")&&fixture::charges==0);
    fixture::balance=50000;
    step();step();
    messages.clear();selectEvent();step();
    pengvin_save_blobs_t story{};
    story.title_touches=[](uintptr_t,pengvin_utf8_t key){assert(str(key)=="Save Game Data");return true;};
    fixture::saves.on_read(0,PENGVIN_UTF8_LIT("SARC0002"),&story);
    fixture::balance=40000;
    fixture::inside=true;fixture::dispatch(nullptr,.5);fixture::inside=false;

    step();step();
    assert(messages.find("ReceiptV1")==std::string::npos&&messages.find("save_boundary=1")!=std::string::npos);
    assert(messages.find("OwnedV1")!=std::string::npos&&messages.find("StorageV1")!=std::string::npos);
    messages.clear();fixture::saves.on_read(0,PENGVIN_UTF8_LIT("SettingsProfileSettings"),&story);step();
    assert(messages.find("SetupV2")==std::string::npos);
    fixture::balance=50000;
    puts("PASS  save switch during pending receipt, fresh vehicle scan, settings read ignored, no save writes");
    puts("PASS  native request balance change observed once, ignored exit, zero mod debits");
    screen.clear();fixture::badModel=true;put(0xd0,9u);step();
    assert(messages.find("unique=0")!=std::string::npos);
    assert(screen.empty()&&messages.find("list_price=0")!=std::string::npos);
    screen.clear();logOn=false;step();messages.clear();selectEvent();step();
    assert(screen.empty()&&messages.find("SelectV1")==std::string::npos);
    fixture::badModel=false;put(0x310,0xb05c3242u);step();assert(screen.empty());
    put(0x310,0x3d4d7e7bu);step();assert(screen.empty());
    screen.clear();put(8,0u);step();assert(screen.empty()&&fixture::charges==0);
    logOn=true;step();
    auto query=[&](){
        uint64_t cells[]={0x1234,0};
        const auto& q=fixture::watch[10];
        assert(!q.pre(10,q.hash,cells,2,cells));cells[0]=1;
        q.post(10,q.hash,cells,2,cells);
    };
    messages.clear();query();step();assert(messages.find("RouteV1")==std::string::npos);
    auto& costCall=fixture::watch[21];
    uint64_t costArgs[]={0x598ef90a,arena+0x600,0};
    for(int i=0;i<4;i++)assert(!costCall.pre(21,costCall.hash,costArgs,3,&ok));
    costArgs[0]=123;assert(!costCall.pre(21,costCall.hash,costArgs,3,&ok));step();
    assert(messages.find("PriceQueryV1 query=11 fee=598ef90a")!=std::string::npos);
    assert(messages.find("PriceQueryV1")==messages.rfind("PriceQueryV1"));
    messages.clear();
    put(0x508,0xe15de0a1u);selectEvent();query();query();step();
    assert(messages.find("phase=1 query=unlock id=00001234 result=1")!=std::string::npos);
    assert(messages.find("query=unlock")==messages.rfind("query=unlock"));
    assert(messages.find("result=1 caller=1")!=std::string::npos);
    fixture::caller=9;query();step();
    assert(messages.find("result=1 caller=2")!=std::string::npos);
    fixture::caller=5;
    step();messages.clear();query();step();assert(messages.find("query=unlock")==std::string::npos);
    put(8,1u);put(0x310,0xb05c3242u);put(0x118,1u);step();step();step();
    put(0x508,0x2550b557u);selectEvent();query();step();
    assert(messages.find("phase=2 query=unlock")!=std::string::npos);
    assert(messages.find("phase=2 query=layout_bits id=00000000 result=2")!=std::string::npos);
    put(0x144,1u);put(0x14c,0u);query();step();
    assert(messages.find("phase=2 query=layout_bits id=00000002 result=1")!=std::string::npos);
    put(0x310,0x3d4d7e7bu);step();
    put(0x508,0x07d79629u);selectEvent();query();step();
    assert(messages.find("phase=3 query=unlock")!=std::string::npos);
    logOn=false;step();messages.clear();selectEvent();query();step();
    assert(messages.find("RouteV1")==std::string::npos);
    put(8,0u);step();
    puts("PASS  scoped open, vehicle and request queries, aliased native results, deduplication, expiry, focus without selecting and opt-out");
    puts("PASS  no separate HUD panel, base price lookup, failed model match, selection filters, closure, opt-out and no charge");
    active=false; reads=0; step(); assert(!reads);
    active=true; std::memset(data,0,sizeof data);
    for(size_t i=12;i<sizeof data;i+=8) put(i,0xbb08193cu);
    step(); assert(reads<=19);
    cb.shutdown(0);
    drivingMock=true;
    fixture::paintFails=false;
    #include "phone_test.inc"
    #include "cases.inc"
    dlclose(so);
    using namespace pricing;
    auto available=Location::available;
    auto standard=Member::standard, premium=Member::premium;
    for(auto member:{standard,premium}){
        auto q=preview(Location::impound,Damage::clean,0,9999,member,75);
        assert(q.result==Result::pickup && !q.cash);
        int expected[]={0,375,1250,5000,7500,9375};
        int standardTotal[]={100,550,1600,6100,9100,11350};

        int i=0;
        for(auto d:{Damage::clean,Damage::cosmetic,Damage::moderate,Damage::severe,Damage::disabled,Damage::totaled}){
            q=preview(available,d,50000,60000,member,100);
            assert(q.result==Result::quoted&&q.repair==expected[i]);
            assert(q.cash==standardTotal[i]&&!q.savings);
            assert(q.cash==q.repair+q.fee+q.delivery-q.savings);
            ++i;
        }
    }
    scooter::Request damaged{{1,2,3,4},100,1,295,scooter::Presentation::dollars};
    assert(damaged.original()==396);
    assert(damaged.quote(available,Damage::moderate,25500,5000,standard).cash==867);
    assert(damaged.quote(available,Damage::moderate,25500,5000,premium).cash==867);
    assert(damaged.quote(available,Damage::clean,25500,5000,premium).result==Result::unresolved);
    assert(damaged.quote(available,Damage::moderate,25500,5000,Member::unknown).result==Result::unresolved);
    damaged.layout=scooter::Presentation::credits;
    assert(damaged.quote(available,Damage::moderate,25500,5000,standard).result==Result::unresolved);
    assert(damaged.quote(available,Damage::moderate,25500,5000,premium).result==Result::unresolved);
    puts("PASS  recorded Granger 101 and 396 native totals, 867 regardless of saved plan, credits rejected, delayed field, stale condition");
    assert(canBuy(standard,12500,Plan::discount)&&!canBuy(premium,50000,Plan::discount));
    assert(!canBuy(standard,12499,Plan::discount)&&!canBuy(Member::locked,50000,Plan::discount));
    auto discounted=preview(available,Damage::moderate,25500,737,premium,101,Plan::discount);
    assert(discounted.cash==737&&discounted.savings==130&&discounted.result==Result::quoted);
    assert(preview(available,Damage::moderate,25500,736,premium,101,Plan::discount).result==Result::insufficient);
    for(auto tier:{Damage::cosmetic,Damage::moderate,Damage::severe,Damage::disabled,Damage::totaled}){
        auto refusal=atShop(Shop::station,tier,25500,INT32_MAX);
        assert(refusal.result==Result::garageRequired&&!refusal.cash&&!refusal.repair);
        assert(atShop(Shop::garage,tier,25500,INT32_MAX).cash==repairCost(tier,25500));
    }
    assert(atShop(Shop::garage,Damage::cosmetic,25500,191).cash==191);
    assert(atShop(Shop::garage,Damage::cosmetic,25500,190).result==Result::insufficient);
    assert(atShop(Shop::station,Damage::unknown,25500,191).result==Result::unresolved);
    puts("PASS  station repairs refused across all damage tiers, shared garage quote, future discount isolated from v1 and exact affordability");
    auto rounded=preview(available,Damage::cosmetic,10050,1000,premium,108);
    assert(rounded.repair==75&&rounded.fee==15&&!rounded.savings&&rounded.cash==198);
    assert(!canBuy(standard,12500)&&!canBuy(standard,12499)&&!canBuy(premium,50000));
    assert(!canBuy(Member::unknown,50000)&&!canBuy(Member::locked,50000));
    assert(preview(available,Damage::totaled,0,5000,premium,100).result==Result::unresolved);
    assert(preview(available,Damage::unknown,0,5000,premium,100).result==Result::unresolved);
    assert(preview(available,Damage::clean,0,5000,Member::unknown,100).result==Result::unresolved);
    assert(preview(available,Damage::clean,0,5000,premium,{}).result==Result::unresolved);
    assert(preview(available,Damage::clean,0,100,premium,100).result==Result::quoted);
    assert(preview(available,Damage::clean,0,99,premium,100).result==Result::insufficient);
    assert(preview(available,Damage::severe,50000,6100,premium,100).result==Result::quoted);
    assert(preview(available,Damage::severe,50000,6099,premium,100).result==Result::insufficient);
    assert(repairCost(Damage::cosmetic,10050)==75);
    assert(repairCost(Damage::cosmetic,3000000)==5000);
    assert(repairCost(Damage::moderate,3000000)==40000);
    assert(repairCost(Damage::severe,3000000)==150000);
    assert(repairCost(Damage::disabled,3000000)==300000);
    assert(repairCost(Damage::totaled,3000000)==562500);
    auto capped=preview(available,Damage::severe,3000000,200000,premium,100);
    assert(capped.repair==150000&&capped.fee==30000&&!capped.savings&&capped.cash==180100);
    assert(repairCost(Damage::severe,250000)==25000);
    puts("PASS  four capped tiers, uncapped rebuild, repair fee only");
    assert(repairCost(Damage::moderate,100000)==2500);
    assert(!repairCost(Damage::severe,0));
    assert(!repairCost(Damage::disabled,-1));
    assert(repairCost(Damage::totaled,2147483647)==402653184);
    assert(trade(7250,Damage::clean,58000)->amount==7250);
    assert(trade(5500,Damage::moderate,44000)->amount==4400);
    assert(trade(14150,Damage::moderate,130000)->amount==10900);
    assert(trade(14150,Damage::severe,130000)->amount==1150);
    assert(shopOffer(14150,255,Damage::clean,130000,false)->amount==14150);
    assert(shopOffer(14150,255,Damage::clean,130000,true)->amount==14150);
    assert(shopOffer(13800,350,Damage::severe,130000,true)->amount==1150);
    assert(shopOffer(12965,1185,Damage::totaled,130000,true)->amount==250);
    assert(shopOffer(190,5,Damage::cosmetic,10000,true)->amount==250);
    assert(shopOffer(190,0,Damage::clean,10000,true)->amount==190);
    assert(!shopOffer(0,0,Damage::clean,130000,false));
    assert(!shopOffer(13800,UINT32_MAX,Damage::severe,130000,true));
    assert(!shopOffer(13800,350,Damage::unknown,130000,true));
    assert(!proceeds(Disposal::sale,available,Damage::clean,false,0));
    puts("PASS  paid offers only, unchanged clean price after repair, exact damaged deduction and $250 minimum");
    assert(trade(14150,Damage::disabled,130000)->amount==250);
    assert(trade(14150,Damage::totaled,130000)->amount==250);
    assert(!trade(14150,Damage::unknown,130000)&&!trade(0,Damage::clean,0));
    assert(trade(500000,Damage::cosmetic,4000000)->amount==495000);
    assert(trade(500000,Damage::disabled,4000000)->amount==200000);
    assert(trade(500000,Damage::totaled,4000000)->amount==250);
    assert(preview(available,Damage::totaled,2147483647,2147483647,standard,2147483647).result==Result::insufficient);
    assert(preview(available,Damage::severe,50000,6074,standard,75).result==Result::insufficient);
    assert(preview(available,Damage::clean,0,0,premium,0).result==Result::quoted);
    assert(proceeds(Disposal::sale,available,Damage::moderate,false,4000)==4000);
    assert(proceeds(Disposal::scrap,available,Damage::totaled,false,{})==250);
    assert(!proceeds(Disposal::sale,available,Damage::totaled,false,4000));
    assert(!proceeds(Disposal::scrap,available,Damage::totaled,true,{}));
    assert(!proceeds(Disposal::scrap,Location::impound,Damage::totaled,false,{}));
    puts("PASS  before unlock, no upgrades, existing plan, fare rounding, observational capture");
    puts("PASS  selection, page changes, invalid reads, scan budget and offline repair and disposal prices");
    puts("PASS  simulated host, version guard, live controls, cadence, performance records and opt-out");
}
