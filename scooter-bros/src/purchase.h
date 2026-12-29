#pragma once
// Title 1794606036. Each commit handler checks its managed argument against
// the type name at +16. Its payload starts after the 8-byte type pointer.
// The title passes payload+12 to the item index. This is a fee key, not
// a price. No balance, inventory or saved plan data is written here.
namespace purchase {
constexpr uint32_t upgrade=0x0d2057ff;
constexpr U commits[]={0xc9edcc5cd8aed9fd,0xfe42d314ae5bfd32,0x33a0bcdc3d828de9,0x805257db900f3de4};
constexpr U classes[]={0x69a0a6591f2f2000,0xf6d4fcb9b1a6f05f,0x9b813a27962797a4,0x00447d103c1b7c54};
constexpr unsigned count=sizeof(commits)/sizeof(U);
bool relevant(uint32_t fee){
    switch(fee){
        case shop::tune:case shop::gas:case 0xe2115a20:case 0x1788b774:case upgrade:case 0x13141aa7:case 0x3de4bec2:case 0xef03c121:
        case 0x32292d5f:case 0xcaf87697:case 0xd0ec5a47:case 0xe471c8d0:
        case 0x598ef90a:case 0xaf278d96:case 0x4e3a9baf:return true;
        default:return false;
    }
}
struct Request { U type; uint32_t kind,source,flags,item; };
static_assert(offsetof(Request,item)==20);
U handles[count]{};
bool rejected=false;
struct Seen {uint32_t op,item;bool refused;int quantity;};
struct Lookup {uint32_t query,fee;};
Lookup costs[16]{};
unsigned used=0,reported=0;
double restart=0;
void lookup(unsigned query,uint32_t fee){
    if(!relevant(fee))return;
    if(elapsed>=restart){used=reported=0;restart=elapsed+5;}
    if(used>=16)return;
    for(unsigned i=0;i<used;++i)if(costs[i].fee==fee&&costs[i].query==query)return;
    costs[used++]={query,fee};
}
Seen seen[12]{};
unsigned pending=0;
bool check(uintptr_t op,U hash,const U* args,uint32_t n,U* out){
    if(op>=count||commits[op]!=hash||!args||!out||n!=2||!uint32_t(args[0])||
       uint32_t(args[0])==UINT32_MAX||!api->config.get_bool(api->config.ctx,enabled))return false;
    auto read=[](uintptr_t p,void* dst,size_t bytes){
        return p>=65536&&p<0x800000000000ull-bytes&&api->memory.read(p,static_cast<uint8_t*>(dst),bytes);
    };
    Request req{};
    U typeName{};
    if((args[1]&7)||!read(args[1],&req,sizeof req)||!relevant(req.item)||
       !stockdb::region(req.type,24)||!read(req.type+16,&typeName,sizeof typeName)||
       typeName!=classes[op])return false;
    // The original handlers return this same signed handle on invalid input.
    int32_t units=-1;
    if(op<2&&(!read(args[1]+24,&units,4)||units<0||units>100000000))units=-1;
    int32_t invalid{};
    bool refuse=api->title_image_size>=0xab3cd84&&read(api->title_base+0xab3cd80,&invalid,sizeof invalid)&&
        ((req.item==shop::tune&&shop::stationDisabled())||
         (req.item==upgrade&&useApp())||(req.item==shop::repair&&shop::garage.guards()));
    if(pending<12&&api->config.get_bool(api->config.ctx,recording)){
        // The request and change converters sign-extend the next field.
        // Compare to displayed cost, never treat this observation as an invoice.
        seen[pending++]={uint32_t(op),req.item,refuse,units};
    }
    if(!refuse)return false;
    out[0]=U(int64_t(invalid));
    if(req.item==shop::tune)shop::state.denyStation(8);
    if(req.item==upgrade)rejected=true;
    return true;
}
void flush(bool trace){
    if(rejected)show("Premium upgrade unavailable.");
    rejected=false;
    if(trace)for(unsigned i=0;i<pending;i++){
        char line[128];
        std::snprintf(line,sizeof line,"FeeV1 commit=%u fee=%08x refused=%d candidate_units=%d",
            seen[i].op,seen[i].item,int(seen[i].refused),seen[i].quantity);
        perf.note(line);
    }
    pending=0;
    if(trace)for(unsigned i=reported;i<used;i++){
        char line[96];
        std::snprintf(line,sizeof line,"PriceQueryV1 query=%u fee=%08x",costs[i].query,costs[i].fee);
        perf.note(line);
    }
    reported=used;
}
}
