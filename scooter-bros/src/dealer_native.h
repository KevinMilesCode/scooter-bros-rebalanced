#pragma once
// Title 1.0.2.1 inventory request ABI. Fixed-width layouts with stable,
// owned storage for the lifetime of the transaction. All offsets in bytes.
namespace dealer {
using Id=uint32_t;
using Wide=uint64_t;
constexpr Id bays[]={0x2255fa35u,0x1142580eu,0xa772847cu};
constexpr unsigned capacity(Id container){
    return container==0xb614395bu?1:container==0x87d55cdeu?2:container==0xfb904456u?3:0;
}
constexpr Wide giveItem=0xfe42d314ae5bfd32ULL,setItemData=0x14cf9c31606769b5ULL;
constexpr Id includedCost=0x82f1e033u;
struct alignas(16) Header {
    Wide pad[2]{},kind=0,reserved[13]{};
};
struct alignas(16) Destination {
    Wide reserved=0;
    Id length=1,capacity=1;
    Wide stride=0,pad[2]{};
    Id parent[4]{};
    Id slot=0;
    Id room[17]{};
};
struct alignas(16) Target {
    Wide reserved=0;
    Id length=1,capacity=1;
    Wide stride=16,pad[3]{};
    Destination* path=nullptr;
    Wide room[9]{};
};
struct alignas(16) Add {
    Header* header=nullptr;
    Id reason=0x05a6c39d,flags=0,unused=0,item=0,amount=1,cost=includedCost;
    Wide reserved=0;
    Target* target=nullptr;
    Wide room[10]{};
};
struct alignas(16) VehicleData {
    Header* header=nullptr;
    Id reserved[13]{};
    Id room[17]{};
};
struct alignas(16) Attach {
    Header* header=nullptr;
    Id reason=0x5fc0cebb,flags=0,category=0x74b31be3,vehicle[4]{},unused=0;
    VehicleData* data=nullptr;
    Wide room[10]{};
};
static_assert(offsetof(Target,path)==48&&offsetof(Destination,parent)==40&&offsetof(Destination,slot)==56);
static_assert(offsetof(Add,item)==20&&offsetof(Add,target)==40&&offsetof(Attach,vehicle)==20&&offsetof(Attach,data)==40);
struct NativeOrder {
    Destination dest{};
    Target to{};
    Header addType{},vehicleType{},attachType{};
    Add add{};
    Attach fit{};
    VehicleData data{};
    void prepare(const Id* parent,Id slot,Id spec){
        addType.kind=0xf6d4fcb9b1a6f05fULL;
        std::memcpy(dest.parent,parent,16);
        dest.stride=20;dest.slot=slot;to.path=&dest;
        add.header=&addType;add.item=spec;add.target=&to;
    }
    void setup(const Id* guid,Id slot,Id serial,Id key,Id property){
        vehicleType.pad[1]=0x1a1;
        vehicleType.kind=0x97d4e296cbede33aULL;
        vehicleType.reserved[0]=0x9728d110abcULL;
        data.header=&vehicleType;
        data.reserved[1]=slot;
        data.reserved[3]=serial;
        data.reserved[6]=key;
        data.reserved[7]=0x20;
        data.reserved[8]=property;
        data.reserved[11]=1;
        attachType.kind=0x86ba714288f9bb91ULL;
        fit.header=&attachType;
        std::memcpy(fit.vehicle,guid,16);
        fit.data=&data;
    }
};
}
