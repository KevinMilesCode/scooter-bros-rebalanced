#pragma once
// 1.0.2.1. Read the mod-component text and the eight visual glyphs
// independently. Never print, persist, regenerate or write either value.
// Locations cross-checked against VISE's scarlett_runtime and the game's
// stored-state copy. A readable glyph array does not prove visible mesh.
struct Plate {
    struct Field {
        U bytes=0;
        bool read=false;
        bool empty()const{
            U x=bytes;
            while(x&&(x&255)==32)x>>=8;
            return !(x&255);
        }
        const char* status(const Field& prior,bool glyphs)const{
            if(!read)return "unknown";
            if(glyphs?bytes==0:empty())return "blank";
            if(!prior.read)return "present";
            return bytes==prior.bytes?"same":"changed";
        }
    } text{},visual{};
    void report(const char* stage,const Plate& prior)const{
        char line[132];
        std::snprintf(line,sizeof line,"PlateV1 stage=%s text=%s glyphs=%s",stage,
            text.status(prior.text,false),visual.status(prior.visual,true));
        perf.note(line);
    }
    static Plate sample(Ref vehicle){
        Plate value{};
        const auto call=api->memory.call_win64;
        if(!vehicle.valid()||!call||session::stale()||!api->natives.on_script_thread())return {};
        auto resolve=[&](U offset,U arg,const uint8_t* code,size_t n)->U{
            uint8_t bytes[16]{};
            const U fn=api->title_base+offset;
            U out=0;uint32_t signal=0;
            if(session::stale()||n>sizeof bytes||!readTitle(fn,bytes,n)||std::memcmp(bytes,code,n)||
               !call(fn,&arg,1,&out,&signal)||signal||!stored::valid(out,0x600))return 0;
            return out;
        };
        constexpr uint8_t lookup[]={0x56,0x48,0x83,0xec,0x20,0xe8,0x76,0x22,0x70,0xff};
        constexpr uint8_t mod[]={0xb8,0x11,5,0,0,0x48,0x8d,0x15,0xd4,0x71,0xd5,5};
        constexpr uint8_t visualCode[]={0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,4,0};
        constexpr uint8_t dataCode[]={0x48,0x83,0xe1,0xf0,0x48,0x8b,0x41,0x28};
        alignas(16) Ref input=vehicle;
        U entity=resolve(0xd35050,U(&input),lookup,sizeof lookup);
        uint32_t idx=0;
        if(!entity||!readTitle(entity+0x9c,&idx,4)||!idx||idx==UINT32_MAX)return {};
        U component=resolve(0x4e681d0,idx,mod,sizeof mod);
        if(component)value.text.read=readTitle(component+0x508,&value.text.bytes,8);
        U view=resolve(0x4ec8c40,idx,visualCode,sizeof visualCode),tag=0;
        if(view&&readTitle(view+8,&tag,8)&&stored::valid(tag&~U(15),0x30)){
            U data=resolve(0x37d880,tag,dataCode,sizeof dataCode),font=0;
            if(data&&readTitle(data+0x88,&font,8)&&font)
                value.visual.read=readTitle(data+0x80,&value.visual.bytes,8);
        }
        return session::stale()?Plate{}:value;
    }
};

// Follow only the player's current car in free roam. Compare changes when
// entering, at a damage-tier change, and at most once per second otherwise.
// No cross-save identities, plate characters or visual bytes go to the log.
struct DrivingPlate {
    Ref vehicle{};
    double next=0;
    Plate last{};
    void observe(const Car& car,bool changed){
        if(!changed&&elapsed<next&&vehicle==car.car)return;
        next=elapsed+1;
        const bool first=!(vehicle==car.car);
        const auto current=Plate::sample(car.car);
        if(first)last={};
        auto differs=[](Plate::Field a,Plate::Field b){
            return a.read!=b.read||(a.read&&a.bytes!=b.bytes);
        };
        if((current.text.read||current.visual.read||last.text.read||last.visual.read)&&
            (first||changed||differs(current.text,last.text)||differs(current.visual,last.visual)))
            current.report(first?"driver-entry":changed?"condition":"driving",last);
        vehicle=car.car;last=current;
    }
} drivingPlate;
