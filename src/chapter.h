#pragma once
namespace chapter {
constexpr uint32_t first=0x73c7b48e; // chapter1, title 1794606036
uint32_t current(){
    uintptr_t manager=0;
    uint32_t id=0;
    if(session::stale()||!readTitle(api->title_base+0x9e24d98,&manager,8)||
       !stored::valid(manager,0x1cc)||!readTitle(manager+0x1c8,&id,4)||id==UINT32_MAX)return 0;
    return id;
}
inline bool coastal(Ref v){
    if(!v.valid())return false;
    auto result=invoke(0x6C660BB25792A0F9,{v.a,v.b,0});
    float pos[4]{};
    std::memcpy(pos,&result.data,sizeof pos);
    const float dx=pos[0]+3092.9f,dy=pos[1]+6608.f;
    return result.ok&&dx*dx+dy*dy<=50.f*50.f&&std::abs(pos[2]-3.5f)<20.f;
}
}
