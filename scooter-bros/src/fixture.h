#include "version.h"
namespace fixture {
using U=uint64_t;
vise_tick_fn dispatch=nullptr;
bool inside=false;
bool registryMode=false,removed=false,impounded=false;
bool edition=false,parked=false,shopScrapping=false;
unsigned cargoMode=0;
unsigned removals=0;
uint32_t owner(){return trunkOwner;}
int credits=0,room=250;bool delayedScrap=false;
void emitRow(U p,uint32_t key){
    uint32_t data[]={0x80000000,0,0,4,0x893f984b,0x80000000,0,0,3,0,0,0,1,0};
    if(wreckMode||impounded||parked){data[3]=6;data[8]=5;data[9]=0x2255fa35u;}
    if(key==12&&cargoMode){data[8]=data[3];data[3]=12;data[4]=0x53511513;data[9]=0x23c538be;}
    if(key==14&&cargoMode>=4){
        data[8]=data[3];data[3]=14;data[4]=cargoMode==5?0x4b8259f1:0xe7481c10;
        data[9]=0x4949c9fe;
    }
    assert(data[3]==key);
    std::memcpy(reinterpret_cast<void*>(p),data,sizeof data);
}
unsigned restored=0,padButtons=0;
bool seated=true,lastLoaded=false,carLoaded=true,emptySeat=false;
bool modified=false,badModel=false,driving=false,allow=false;
U carId=3,value=50000;
int balance=50000,charges=0;
int premiumPaid=0,premiumRoom=20000;
bool rejectCredit=false;
int delayedBooking=0;bool delayBooking=false;
unsigned garageDebits=0,garageRefunds=0,garageFixes=0;
int pocket=0;
unsigned pocketDebits=0,pocketRefunds=0,bankReads=0;
bool garageMode=false,garagePartial=false,garageFailed=false,garageDeclined=false,stationary=true,windowActive=true,keyEnter=false;
bool delayRepair=false,delayRefund=false;
bool malformedCashDebit=false,malformedBankDebit=false;
unsigned greyRows=0,fitCalls=0;
uint32_t mounted[2]={0xd34c67,0xf6f10845};
unsigned blockedPad=0,blockedEnter=0,presses=0,releases=0;
int paintedRow=-1;
uint32_t rowMarker[5]{},markEdge[5]{};
bool carDisabled=false,carTotaled=false;
unsigned nameCalls=0;
int activeOption=0;
unsigned navBlocks=0,controlTaps=0;uint32_t controlKey=0;
uint32_t shop=0,damage=2,method=0;
float health=.7f;
vise_host_api_v1 vise{};
pengvin_config_button_fn push[12]{};
pengvin_native_watch_desc_t watch[57]{};
int unwatch=0,installedWatches=0;
bool failSaleWatch=false;
pengvin_save_watcher_t saves{};
bool watching=false;
uintptr_t caller=5;
vise_status_t bank(void*,U id,vise_native_ctx_v1* d){
    assert(inside);
    if(id==0x5649534554584C47ULL){
        assert(d->arg_count==3&&d->args[1]&&d->args[2]==64);
        const char* word=d->args[0]==0x18da80ad?"Dream":d->args[0]==0xf476ce8c?"Car":nullptr;
        assert(word);++nameCalls;
        std::strcpy(reinterpret_cast<char*>(d->args[1]),word);
        d->return_count=1;d->returns[0]=std::strlen(word);return VISE_OK;
    }
    if(id==0x5649534543415331ULL){
        assert(garageMode&&d->arg_count==2&&d->args[0]==0x96f2de61);
        auto delta=int64_t(d->args[1]);
        assert(delta>=-pocket);
        pocket+=int(delta);
        if(delta<0)++pocketDebits;
        if(delta>0)++pocketRefunds;
        d->return_count=delta<0&&malformedCashDebit?0:1;
        d->returns[0]=pocket;return VISE_OK;
    }
    if(membershipMock&&id==0x56495345424B524DULL){
        assert(!d->arg_count);d->return_count=1;d->returns[0]=premiumRoom;return VISE_OK;
    }
    if(membershipMock&&id==0x56495345424B4352ULL){
        assert(d->arg_count==1&&d->args[0]==12500);++premiumPaid;
        if(!rejectCredit)balance+=12500;
        d->return_count=1;d->returns[0]=rejectCredit?0:12500;return VISE_OK;
    }
    if(id==0x5649534554584C31ULL||id==0x5649534554584C30ULL){
        assert(d->arg_count==((id&1)?2u:1u));
        if(id&1)assert(d->args[1]&&std::strlen(reinterpret_cast<const char*>(d->args[1]))<512);
        d->return_count=1;d->returns[0]=1;return VISE_OK;
    }
    if(id==0x56495345424B4442ULL){
        assert(garageMode&&d->arg_count==1&&d->args[0]>0);
        ++garageDebits;d->return_count=1;
        if(!garageDeclined&&int(d->args[0])<=balance){
            d->returns[0]=d->args[0];
            if(delayBooking)delayedBooking=int(d->args[0]);else balance-=int(d->args[0]);
            if(malformedBankDebit)d->return_count=0;
        }
        return VISE_OK;
    }
    if(id==0x56495345424B4352ULL&&garageMode){
        assert(garageFailed&&d->arg_count==1&&d->args[0]>0);
        ++garageRefunds;d->return_count=1;d->returns[0]=d->args[0];if(!delayRefund)balance+=int(d->args[0]);return VISE_OK;
    }
    if(id==0x56495345424B524DULL){assert(wreckMode&&d->arg_count==0);d->return_count=1;d->returns[0]=room;return VISE_OK;}
    if(id==0x56495345424B4352ULL){
        assert(wreckMode&&d->arg_count==1&&d->args[0]==250&&removed);
        assert(shopScrapping&&removals==1&&!credits);
        ++credits;if(!delayedScrap)balance+=250;d->return_count=1;d->returns[0]=250;return VISE_OK;
    }
    assert(d->arg_count==1);
    d->return_count=1;
    assert(id==0x5649534542414E4B&&d->args[0]==0);
    ++bankReads;
    d->returns[0]=balance;
    return VISE_OK;
}
bool invoke(U id,const U* a,size_t n,U* out,size_t len){
    assert(driving&&len==2);
    switch(id){
        case 0x2383CE86E9D52467:
            assert(garageMode&&n==3&&!a[0]&&a[1]==0xc0381474u&&a[2]==arena+0xb00);
            out[0]=arena+0xbf0;return true;
        case 0x3D12B03B73A11760:case 0xD508CB8181F36F94:
            assert(garageMode&&n==(id==0x3D12B03B73A11760?5u:6u)&&a[0]==arena+0x960&&
                a[n-4]==1&&!a[n-3]&&a[n-2]==1&&uint32_t(a[n-1])==UINT32_MAX);
            ++greyRows;return true;
        case 0x6A8DA5B50C5DE432:
            assert(n==2&&!a[0]);out[0]=a[1]==0x82196002||a[1]==0xd2ee3b1e;return true;
        case 0x045C4FA1175DA798:
            assert(n==3&&!a[0]&&a[2]==0x3f800000u&&(a[1]==0x82196002||a[1]==0xd2ee3b1e));
            ++controlTaps;controlKey=uint32_t(a[1]);out[0]=1;return true;
        case 0x5F92584040AFFA8B:
            assert(n==3&&a[0]==carId&&a[1]==4&&(a[2]==0xe6190438||a[2]==0xa239ac32));
            if(!deliveryMock)return false;
            out[0]=mounted[a[2]==0xa239ac32];return true;
        case 0x326D86CE4371B078:assert(n==2);if(!deliveryMock)return false;out[0]=mounted[1]?2:3;return true;
        case 0x0C94A506AA60A6C2:assert(n==2);return deliveryMock;
        case 0xAC7E989CA0303B7A:assert(n==1);out[0]=a[0]==0xd34c67?0xe6190438:0xa239ac32;return true;
        case 0xF8D9720AB9633C40:{
            assert(deliveryMock&&n==3&&a[0]==carId&&a[1]==4&&!wrongCar&&!wrongGroup);
            assert(a[2]==0xd34c67||a[2]==0xf6f10845);
            unsigned i=a[2]==0xf6f10845;
            assert(mounted[i]==0);mounted[i]=uint32_t(a[2]);++fitCalls;return true;
        }
        case 0x05DEF27D30079634:
            assert(deliveryMock&&n==3&&a[0]==1&&a[1]==2&&a[2]%16==0);
            *reinterpret_cast<U*>(a[2])=0x71000000;++nearbyCalls;return true;
        case 0x8CECADBE873CCEE5:assert(n==2&&a[0]==carId&&a[1]==4);out[0]=stationary;return true;
        case 0x562E51A9867EED7D:
            assert(garageMode&&n==2&&a[0]==carId&&a[1]==4&&(garageDebits||pocketDebits));
            ++garageFixes;if(!garageFailed&&!garagePartial&&!delayRepair)health=1;return !garageFailed;
        case 0x74B9AB107423A466:case 0x0D73985FAA33551B:case 0x1C4136B3954D6E71:
            assert(garageMode&&garagePartial&&n==3&&a[0]==carId&&a[2]==0x3f800000u);health=1.f;return true;
        case 0xB06B500DCD937238: // 0.15.0 regression: incompatible cached state
        case 0x22F74E670A7452D6:
            assert(deliveryMock&&a[0]==carId&&a[1]==4&&!tempState);
            if(id==0xB06B500DCD937238){assert(n==3&&a[2]==1);copyFlags=0xffffffffu;}
            else {assert(n==2);copyFlags=0x1000000fcULL;}
            if(noTemp)return true;
            tempState=true;tempShell=shellDamage;out[0]=1009;++tempCopies;return true;
        case 0x18E5C2204FFA7A1F:
            assert(copyFlags==0x1000000fcULL);
            assert(deliveryMock&&n==1&&a[0]==1009&&tempState);++tempDeletes;tempState=false;return true;
        case 0x3AF90116C7183177:
            assert(deliveryMock&&n==3&&a[2]==0x7570e9f7);
            std::memcpy(out,&shellDamage,4);return true;
        case 0x14E5F2782BB15189:case 0x0BD67FB8D7739376:case 0x0C9944B00BBAAA5B:
            if(a[2]==1009){
                assert(deliveryMock&&tempState&&id==0x14E5F2782BB15189&&n==4&&a[3]==2&&!wrongCar);
                if(!(copyFlags&(1ULL<<32))){out[0]=0;return true;}
                ++tempApplies;health=.8f;shellDamage=tempShell;out[0]=1;return true;
            }
            assert(deliveryMock&&n==(id==0x14E5F2782BB15189?4u:5u)&&a[2]==9&&a[n-1]==2);
            assert(n==4||a[3]==511);
            ++restored;out[0]=1;return true;
        case 0xF5B05E48C919637E:assert(membershipMock);return true;
        case 0x6F9A64F38E2B40A7:case 0xAD6886E212DF34E0:case 0x5729033625EDA6F2:
        case 0x0522993D57192214:return true;
        case 0x18AFB44582A4E077:out[0]=(wreckMode||carTotaled)&&n==2&&a[0]==carId;return true;
        case 0x8F49AC9944BF22DD:
            if(emptySeat)return true;
            [[fallthrough]];
        case 0x6471F11FF69D8A77:out[0]=1;out[1]=2;return true;
        case 0xE5D157829F6B52FE:assert(n==3&&a[1]==2);if(seated){out[0]=carId;out[1]=4;}return true;
        case 0xF4F4E615D069188D:assert(n==0);if(lastLoaded){out[0]=carId;out[1]=4;}return true;
        case 0x5C09919CEC2DCB5D:out[0]=owner();return true;
        case 0x966C9177B27F5C85:assert(n==1&&a[0]==owner());out[0]=1;return true;
        case 0xE7A37576779202C1:{
            assert(n==5&&a[0]==owner()&&a[2]==0x48c58e62&&a[3]==0xa1212100);
            uint32_t guid[4]={0x80000000,0,0,1};
            std::memcpy(reinterpret_cast<void*>(a[4]),guid,sizeof guid);out[0]=1;return true;
        }
        case 0x4023EC4D016F5443:{
            assert(registryMode&&cargoMode>=4&&n==2);
            if(cargoMode==8)return true;
            U info[]={a[0],cargoMode==6?0xeeeeu:0x7a5e4819u,0xe8a72628,0x81c0c69b};
            std::memcpy(reinterpret_cast<void*>(a[1]),info,sizeof info);out[0]=1;return true;
        }
        case 0xD4C7C4BB3265B7A0:{
            assert(n==4&&a[0]==owner());
            uint32_t parent=0;
            std::memcpy(&parent,reinterpret_cast<void*>(a[1]+12),4);
            if(registryMode&&!removed&&cargoMode>=4){
                if(parent==14&&cargoMode==7){out[0]=1;return true;}
                if(parent==((wreckMode||impounded||parked)?6u:4u)){
                    if(a[2]<2){
                        emitRow(a[3],a[2]==0||cargoMode==9?14:12);out[0]=1;
                    }
                    return true;
                }
            }
            if(registryMode&&cargoMode&&!removed&&(parent==12||parent==((wreckMode||impounded||parked)?6u:4u))){
                if(a[2]||(parent==12&&cargoMode!=2))return true;
                uint32_t row[]={0x80000000,0,0,parent==12?13u:12u,cargoMode==3?0xbeefbeefu:0x53511513u,0x80000000,0,0,parent,0x23c538beu};
                std::memcpy(reinterpret_cast<void*>(a[3]),row,sizeof row);out[0]=1;return true;
            }
            if(wreckMode||impounded||parked){
                if(a[2]||parent>=6||(parent==5&&removed))return true;
                uint32_t ids[]={0,0xbad2e902u,0x11111111u,0x7bcb4abau,0x46e1135fu,0x893f984bu};
                if(impounded){ids[1]=0xf773fc77u;ids[2]=0xd6b5e984u;}
                uint32_t slots[]={0,0x7802a00fu,0xe99f1e83u,0x8d67a626u,0x48c26615u,0x2255fa35u};
                uint32_t row[]={0x80000000,0,0,parent+1,ids[parent],0x80000000,0,0,parent,slots[parent]};
                std::memcpy(reinterpret_cast<void*>(a[3]),row,sizeof row);out[0]=1;return true;
            }
            if(a[2]||parent>=4||(parent==3&&removed))return true;
            uint32_t item=parent==1?0x87c367a9:parent==2?(edition?0xab5bbf65:0x9d966c16):0x893f984b;
            uint32_t row[]={0x80000000,0,0,parent+1,item,0x80000000,0,0,parent,0};
            std::memcpy(reinterpret_cast<void*>(a[3]),row,sizeof row);out[0]=1;return true;
        }
        case 0x3B546F7668FF1710:
            assert(registryMode&&n==4&&a[0]==owner());
            if(!removed){emitRow(a[2],reinterpret_cast<const uint32_t*>(a[1])[3]);out[0]=1;}return true;
        case 0x57630A15EAAA0AC4:{
            assert(registryMode&&shopScrapping&&!removed&&n==2&&a[0]==owner());
            uint64_t body[8],desc[4];
            std::memcpy(body,reinterpret_cast<void*>(a[1]),sizeof body);
            std::memcpy(desc,reinterpret_cast<void*>(body[0]),sizeof desc);
            assert(desc[2]==0x5c1d1191fbc36cf7ULL&&body[1]==0x2580f5bb&&body[2]==0x893f984b00000000ULL);
            assert(body[3]==0x80000000&&body[4]==((wreckMode||impounded||parked)?0x600000000ULL:0x400000000ULL)&&body[5]==1);
            out[0]=1001;removed=true;++removals;return true;
        }
        case 0x4FC0409EFDA5E4E0:
            assert(n==2&&a[0]==owner());out[0]=arena+0x600;return true;
        case 0x6C660BB25792A0F9:{
            float xyz[4]={atCoastal?-3092.f:0.f,-6609.f,3.f,0.f};
            std::memcpy(out,xyz,sizeof xyz);return true;
        }
        case 0x6DEF2C9A2589560C:out[0]=0x01A1AE9AB2380F78ULL;return true;
        case 0xDE8970004F3DF5DE:out[0]=modified?321:123;return true;
        case 0xD1F0E9882BD42914:out[0]=a[0]!=carId||carLoaded;return true;
        case 0xF09D8C864792D64E:out[0]=!carDisabled;return true;
        case 0x81CC3E91BDEEC47A:case 0xBC4DDF7E6F240053:case 0x92AF6741E1A564CA:
            assert(n==2&&a[0]==carId&&a[1]==4);std::memcpy(out,&health,4);return true;
        default:assert(false);return false;
    }
}
unsigned pages=0,hides=0;bool phoneVisible=false,paintFails=false;
void prepare(pengvin_host_api_t& h){
    h.natives.exists=[](U){return true;};
    h.input.window_focused=[](){return windowActive;};
    h.input.is_key_down=[](uint8_t key){return key==PENGVIN_VK_RETURN&&keyEnter;};
    h.input.block_title=[](uintptr_t,uint32_t mask){
        if(mask==PENGVIN_BLOCK_PAD_NAV){assert(!garageMode);++navBlocks;return;}
        assert(garageMode&&mask==(PENGVIN_BLOCK_PAD_NAV|PENGVIN_BLOCK_MOUSE));++blockedPad;
    };
    h.input_ext.block_key=[](uintptr_t,uint8_t key){
        assert(garageMode);
        if(key==PENGVIN_VK_ESCAPE)++blockedCancel;
        if(key==PENGVIN_VK_RETURN)++blockedEnter;
        if(key==PENGVIN_VK_DOWN)++blockedDown;
        if(key==PENGVIN_VK_E)++blockedTabSwitch;
    };
    h.input_ext.inject_key=[](uintptr_t,uint8_t,bool down){
        if(down)++presses;else ++releases;
        assert(false&&"phone navigation must not synthesize keyboard input");
        return false;
    };
    h.input.pad_state=[](uint32_t slot,pengvin_pad_t* pad){assert(!slot);pad->buttons=padButtons;return true;};
    h.memory.call_win64=[](uintptr_t func,const U* args,size_t n,U* result,uint32_t* signal){
        assert((drivingMock||wreckMode||deliveryMock||plateTest)&&n==1);
        if(func==base+0xd35050){assert(args[0]);*result=base+(*reinterpret_cast<const U*>(args[0])==703?0x2000:0x1000);}
        else if(func==base+0x4e681d0){assert(args[0]==18);*result=base+0x6000;}
        else if(func==base+0x4ec8c40){assert(args[0]==18);*result=base+0x7000;}
        else if(func==base+0x37d880){assert(args[0]==base+0x90a7);*result=base+0x8000;}
        else {assert(func==base+0x50da490&&(args[0]==18||args[0]==19));*result=base+(args[0]==18?0x2000:0x3000);}
        *signal=0;return true;
    };
    // Garage-only build must never install a separate phone tile.
    h.phone.add=[](uintptr_t,const pengvin_phone_app_t*)->uint32_t{assert(false);return 0;};
    h.screens.watch=[](uintptr_t,const pengvin_screen_watcher_t* w,uintptr_t u)->uint64_t{
        assert(w->width==512&&w->height==1024&&w->on_read);
        w->on_read(u,151,nullptr,0);return 909;
    };
    h.screens.paint=[](uintptr_t,uint64_t id,const pengvin_screen_paint_t* p){
        assert(id==909&&p->screen==151);
        if(p->pixels&&paintFails)return false;
        phoneVisible=p->pixels!=nullptr;
        if(phoneVisible){
            assert(p->width==512&&p->height==1024&&p->stride==2048);
            paintedRow=-1;
            auto mintCard=[&](int x){
                const auto* px=p->pixels+202*p->stride+4*x;
                return px[0]==160&&px[1]==239&&px[2]==213;
            };
            activeOption=int(mintCard(43))+2*int(mintCard(285));
            for(int row=0;row<5;++row){
                auto* px=p->pixels+(515+74*row)*p->stride+4*21;
                auto rgb=[&](int x){
                    auto* mark=px+4*(x-21);
                    return (uint32_t(mark[0])<<16)|(uint32_t(mark[1])<<8)|mark[2];
                };
                rowMarker[row]=rgb(46);markEdge[row]=rgb(52);
                if(px[0]==250&&px[1]==249&&px[2]==252)paintedRow=row;
            }
            assert(p->pixels[0]==37&&p->pixels[1]==34&&p->pixels[2]==41&&p->pixels[3]==255);++pages;
        }else ++hides;
        return true;
    };
    h.screens.unwatch=[](uintptr_t,uint64_t id){assert(id==909&&!phoneVisible);return true;};
    h.toast=[](uintptr_t,pengvin_utf8_t,uint32_t){};
    h.natives.invoke=invoke;
    h.natives.script_thread=[](){return caller;};
    h.saves.watch=[](uintptr_t,const pengvin_save_watcher_t* w,uintptr_t)->U{
        assert(!watching&&w&&w->on_read&&!w->on_write&&!w->on_write_done);
        saves=*w;watching=true;return 912;
    };
    h.saves.unwatch=[](uintptr_t,U handle){assert(watching&&handle==912);watching=false;return true;};
    h.native_watch.watch=[](uintptr_t,const pengvin_native_watch_desc_t* d)->U{
        assert(d->user<57&&((d->user<6||d->user==53||d->user==54||d->user==56)?!!d->post:!!d->pre));
        if(failSaleWatch&&d->user==55)return 0;
        assert(!watch[d->user].hash);++installedWatches;
        watch[d->user]=*d;return d->user+1;
    };
    h.native_watch.unwatch=[](uintptr_t,U id){
        assert(id&&id<=57&&watch[id-1].hash);watch[id-1]={};++unwatch;return true;
    };
    h.events.emit=[](uintptr_t,pengvin_utf8_t topic,pengvin_utf8_t json,uint32_t){
        assert(str(topic)=="vise:register_plugin");
        unsigned long long address=0;
        assert(std::sscanf(str(json).c_str(),R"({"name":"scooter-bros","init":"0x%llx)",&address)==1);
        auto fn=reinterpret_cast<vise_plugin_entry_fn>(address);
        vise.size=sizeof vise;vise.abi_major=1;vise.abi_minor=10;vise.invoke_native=bank;
        vise.register_tick=[](void*,vise_tick_fn f,void*,vise_handle_t*){dispatch=f;return VISE_OK;};
        vise_plugin_info_v1 info{};
        assert(fn(&vise,&info)==VISE_OK);
        assert(info.name.data&&info.version.data);
        assert(std::string(info.name.data,info.name.len)+" "+
               std::string(info.version.data,info.version.len)==MOD_LABEL);
        return true;
    };
    h.config.register_button=[](uintptr_t,pengvin_utf8_t,pengvin_utf8_t,pengvin_utf8_t,
                                 pengvin_config_button_fn fn,uintptr_t index)->uint32_t{
        assert(index>0&&index<10);push[index]=fn;return 20+index;
    };
    h.config.register_choice=[](uintptr_t,pengvin_utf8_t key,pengvin_utf8_t,pengvin_utf8_t,
        const pengvin_utf8_t*,size_t count,uint32_t selected,pengvin_config_choice_fn,uintptr_t)->uint32_t{
        assert(selected<count);return str(key)=="trial_shop"?7:str(key)=="trial_damage"?8:9;
    };
    h.config.get_choice=[](uintptr_t,uint32_t k){return k==7?shop:k==8?damage:method;};
}
}
