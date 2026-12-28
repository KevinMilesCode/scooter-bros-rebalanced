#pragma once
// The HUD list is shared between scripts. Never assume the first row
// belongs to Repair. Match this script's freshly returned text handle
// to the exact inserted title before changing its enabled argument.
namespace shop::row {
constexpr uint32_t label=0x2e3f7351;
constexpr U calls[]={0x3D12B03B73A11760,0xD508CB8181F36F94,0x868B9264EC2C9BAA,
    0x147BAA06E0592E15,0x88FE6F8BBBDA6E46,0x42233A4468AF2D55,0x0F8F552D681885A3,
    0x9D63480FCE794239};
constexpr unsigned count=sizeof calls/sizeof *calls;
U handles[count]{};
struct Menu {
    U text=0;
    double until=0;
    int rows=-1,disabled=-1;
    bool labelSeen=false;
} menu;
bool active(){return garage.open()&&stationDisabled()&&!focus.bound()&&!session::stale();}
void localized(uintptr_t index,U hash,const U* a,uint32_t n,const U* out){
    if(index<28||index>=31||hash!=native[index-28]||!a||n<2||!out||session::stale())return;
    auto key=uint32_t(a[1]);
    if(key==freeText||key==confirmText){
        if(out[0]&&out[0]!=UINT64_MAX&&(key==freeText||
           (index==29&&n==3&&uint32_t(a[0])==0xfa0954f4)))garage.prompt(key);
        return;
    }
    if(out[0]&&out[0]==menu.text)menu.text=0;
    if((key!=repair&&key!=label)||!out[0]||out[0]==UINT64_MAX||!state.supported())return;
    menu.text=out[0];menu.until=elapsed+.3;
    if(!menu.labelSeen){perf.note("GarageRowV1 repair text identified");menu.labelSeen=true;}
}
bool before(uintptr_t index,U hash,const U* a,uint32_t n,U*){
    static thread_local bool inside=false;
    if(inside||index<44||index>=44+count||calls[index-44]!=hash||session::stale())return false;
    unsigned op=unsigned(index-44);
    if(op==2||op==3){menu={};if(op==2)menu.rows=0;return false;}
    if(!a||!stationDisabled()){menu={};return false;}
    if(op>=4&&op<=6){menu={};return false;}
    if(op==7){
        if(n!=2||menu.disabled<0||a[1]!=U(menu.disabled)||!a[0]||!active())return false;
        // This row was already inserted grey. Do not re-enable it under
        // the modal. Other row states, including Respray, pass through.
        return true;
    }
    if(n!=(op?6u:5u)){menu={};return false;}
    int pos=int32_t(a[n-1]);
    if(pos==-1)pos=menu.rows;
    if(pos<0||pos>menu.rows||menu.rows>=128){menu.rows=menu.disabled=-1;pos=-1;}
    else{
        if(menu.disabled>=pos)++menu.disabled;
        ++menu.rows;
    }
    if(!menu.text||a[0]!=menu.text||elapsed>=menu.until)return false;
    menu.text=0;
    if(!active()||a[n-3]!=1||!api->natives.on_script_thread())return false;
    U copy[6]{},result[2]{};
    std::memcpy(copy,a,n*sizeof(U));copy[n-3]=0;
    inside=true;
    ++perf.calls;
    bool accepted=api->natives.invoke(hash,copy,n,result,2);
    inside=false;
    if(accepted){
        menu.disabled=pos;
        perf.note("GarageRowV1 native Repair inserted disabled");
    }
    return accepted;
}
}
