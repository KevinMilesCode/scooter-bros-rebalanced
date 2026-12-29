#pragma once
namespace standardFee {
using namespace registration;
constexpr U kitQuery=0xde8970004f3df5de;
U kitHandle=0;
struct State {
    Price quoted{};
    Ref caller{},current{};
    Id frameKit=0;
    bool roaming=false,reported=false;
    double checkAt=0;
    Price pending{};
    bool ready()const{
        return kitHandle&&purchase::handles[1]&&api->memory.write&&
          !session::stale()&&roaming&&api->config.get_bool(api->config.ctx,enabled)&&
          api->config.get_bool(api->config.ctx,standardRegistration);
    }
    void tick(){
        frameKit=0;current={};
        if(elapsed<checkAt)return;
        checkAt=elapsed+.12;
        roaming=api->config.get_bool(api->config.ctx,standardRegistration)&&freeRoam();
        if(!roaming){quoted={};caller={};}
    }
    void kit(const U* args,const U* out,Id n){
        if(args&&n==2&&out){frameKit=Id(out[0]);current={args[0],args[1]};}
    }
    bool write(Ptr where,Id v){
        return api->memory.write(where,reinterpret_cast<const uint8_t*>(&v),4);
    }
    void quote(const U* args,Id n,const U* result){
        if(!args||!frameKit||(n!=5&&n!=6)||Id(args[1])!=1||!result||!Id(*result)||
           !Id(args[0])||pending||!ready())return;
        auto* e=find(Id(args[0]));
        if(!e||e->kit!=frameKit)return;
        // A native watch runs outside the launcher's tick-thread scope.
        // Keep the actual two-word vehicle identity seen in this frame.
        if(!current.valid())return;
        Price price=resolve(api->title_base,e,readTitle);
        auto addr=amount(api->title_base,args[2],price,readTitle);
        if(!addr||session::stale()||!write(addr,price.standard))return;
        if(quoted.edition!=e||!(caller==current))reported=false;
        quoted=price;caller=current;
        if(!reported){
            char buf[120];
            std::snprintf(buf,sizeof buf,"RegistrationV1 quote model=%08x stock=%u standard=%u",e->base,price.original,price.standard);
            perf.note(buf);reported=true;
        }
    }
    // Only the game's synchronous native commit consumes the edition's
    // catalog component. Leave the original bundle and ownership path alone.
    // Post restores before control returns to the script. Also call this
    // from tick/teardown if a later pre-watch swallowed the native.
    void restore(){
        if(!pending)return;
        auto old=pending;
        Ptr ptr=0;
        int live=stockdb::listPrice(api->title_base,old.edition->item,readTitle,0,nullptr,true,stockdb::buy,&ptr);
        if(ptr!=old.component||Id(live)!=old.standard){
            perf.note("RegistrationV1 component changed externally, no write");
        }else if(!write(ptr,old.original)){
            perf.note("RegistrationV1 restore failed, retry pending");return;
        }else perf.note("RegistrationV1 original fee restored");
        pending={};quoted={};caller={};reported=false;
    }
    bool commit(const U* args,Id n,U* out){
        if(!quoted||pending||!args||n!=2||!out||!ready()||frameKit!=quoted.edition->kit||
           (Id(args[0])&0xf0000000u)!=0xc0000000u||!(caller==current))return false;
        if(!paidRow(api->title_base,args[1],quoted,readTitle))return false;
        auto check=resolve(api->title_base,quoted.edition,readTitle);
        int32_t invalid{};
        if(!readTitle(api->title_base+0xab3cd80,&invalid,4))return false;
        if(!session::stale()&&check.component&&check.component==quoted.component&&
           check.original==quoted.original&&check.standard==quoted.standard&&
           write(check.component,check.standard)){
            pending=check;
            perf.note("RegistrationV1 native registration requested");return false;
        }
        out[0]=U(int64_t(invalid));return true;
    }
} state;
}
