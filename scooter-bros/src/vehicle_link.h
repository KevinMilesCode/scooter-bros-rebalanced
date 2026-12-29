#pragma once
// 1.0.2.1 physical ownership link. The game stores each pair of GUID
// words in the opposite order. The last pair identifies the instance
// across world and registered representations of the same car.
struct VehicleLink {
    uint32_t inventory=0,high=0,low=0,kind=0,group=0;
    bool known()const{return (inventory&0xf0000000)==0xc0000000&&(high||low);}
    bool matches(uint32_t owner,const uint32_t* guid)const{
        return known()&&owner==inventory&&guid&&guid[0]==kind&&guid[1]==group&&guid[2]==high&&guid[3]==low;
    }
    static VehicleLink inspectLink(Ref v){
        auto call=api->memory.call_win64;
        if(!v.valid()||!call||session::stale()||!api->natives.on_script_thread())return {};
        static constexpr uint8_t lookup[]={0x56,0x48,0x83,0xec,0x20,0xe8,0x76,0x22,0x70,0xff};
        static constexpr uint8_t extension[]={0xb8,0x11,0x05,0,0,0x48,0x8d,0x15,0x14,0x4f,0xae,0x05};
        const auto first=api->title_base+0xd35050,second=api->title_base+0x50da490;
        uint8_t head[12]{};
        if(!readTitle(first,head,sizeof lookup)||std::memcmp(head,lookup,sizeof lookup)||
           !readTitle(second,head,sizeof extension)||std::memcmp(head,extension,sizeof extension))return {};
        U motor=0,component=0,arg=U(&v);uint32_t signal=0,index=0,words[6]{};
        if(!call(first,&arg,1,&motor,&signal)||signal||motor<65536||motor>=0x7fffffffff00ULL||
           !readTitle(motor+0x9c,&index,4)||index==UINT32_MAX)return {};
        arg=index;
        if(!call(second,&arg,1,&component,&signal)||signal||component<65536||component>=0x7fffffffe000ULL||
           !readTitle(component+0x1030,words,sizeof words)||session::stale())return {};
        return {words[0],words[5],words[4],words[3],words[2]};
    }
};
