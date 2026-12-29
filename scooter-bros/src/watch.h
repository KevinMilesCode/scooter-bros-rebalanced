#pragma once
// The phone Select callback can change a temporary quote or cancel an unverified request. A native call is evidence of a request, not its purpose or success.
constexpr U hashes[]={modelKeyId,fixedId,partId,removeId,0x0D8086C86FDC8EFC,0x635B9DBEC306DF1D};
U handles[6]{};
std::atomic<bool> tracking{false};
std::atomic<unsigned> calls[4]{};
std::atomic<U> lastModel{};
double reportAt=0;
// Post callbacks and tick share the script thread. A peek may repeat until
// consumed. Save only the first selection per frame and keep all I/O in tick.
struct PhoneEvents {
    uint32_t page=0,serial=0,row=0,parameter=0;
    unsigned lines=0;
    bool pending=false,hover=false;
    uint32_t hoverRow=0,hoverValue=0;
    unsigned moves=0;
    uint16_t changes[20]{};
    unsigned changed=0,updates=0;
    void field(const U* args,uint32_t n){
        if(!page||!args||n!=1||updates>=16||changed>=20)return;
        const auto offset=focus.fieldOffset(args[0]);
        if(offset<0xfc||offset==0x100||offset==0x104)return;
        for(unsigned i=0;i<changed;++i)if(changes[i]==offset)return;
        changes[changed++]=uint16_t(offset);
    }
    void peek(const U* args,uint32_t n,const U* out){
        if(!args||!out||n!=2||!(out[0]&255)||
           uint32_t(args[0])!=0xc44a10d7||args[1]<65536||args[1]>UINTPTR_MAX-12)return;
        uint32_t e[3]{};
        if(!api->memory.read(args[1],reinterpret_cast<uint8_t*>(e),sizeof e))return;
        if(useApp())joey::phone(e);
        if(e[0]==0xb841988c&&e[2]==0xe15de0a1&&useApp()){
            garageList::list.enter();handset.enterService({});remaining=0;
        }
        if(e[0]==0x984750e7&&!focus.servicePage()&&!handset.renaming){
            garageList::list.move(e[1],e[2]);remaining=0;
        }
        if(e[0]==0xb841988c&&useApp()&&
           (membership::refund.event(args[1],e[2])||checkout.event(args[1],e[2],e[1])))return;
        if(e[0]==0x984750e7&&focus.onService()&&!handset.renaming)handset.highlight(e[1]);
        if(!route::gate.enabled)return;
        if(e[0]==0x984750e7&&page==0x3d4d7e7b&&moves<16){
            if(!moves||e[1]!=hoverRow||e[2]!=hoverValue){
                hoverRow=e[1];hoverValue=e[2];hover=true;
            }
            return;
        }
        if(e[0]!=0xb841988c)return;
        if(e[2]==0xe15de0a1){route::gate.start(1);return;}
        if(e[2]==0x2550b557&&(page==0xb05c3242||route::gate.phase==1))route::gate.start(2);
        if(!page||pending||lines>=48)return;
        if(e[2]==0x07d79629&&page==0x3d4d7e7b)route::gate.start(3);
        row=e[1];parameter=e[2];pending=true;
    }
    void flush(uint32_t frame){
        if(hover){
            char line[120];
            std::snprintf(line,sizeof line,"HighlightV1 frame=%u service_row=%u parameter=%08x",frame,hoverRow,hoverValue);
            perf.note(line);hover=false;++moves;
        }
        if(changed){
            char msg[208];
            int used=std::snprintf(msg,sizeof msg,"FieldsV1 frame=%u previous_page=%08x record=%u offsets",frame,page,serial);
            for(unsigned i=0;i<changed;i++)used+=std::snprintf(msg+used,sizeof msg-size_t(used)," %03x",unsigned(changes[i]));
            perf.note(msg);changed=0;++updates;
        }
        if(!pending)return;
        pending=false;++lines;
        char line[160];
        std::snprintf(line,sizeof line,"SelectV1 frame=%u previous_page=%08x record=%u row=%u parameter=%08x",
            frame,page,serial,row,parameter);
        perf.note(line);
    }
} events;
void observe(uintptr_t index,U,const U* args,uint32_t n,const U* out){
    if(!tracking.load()||session::stale())return;
    if(index==5){
        if(salesLive)resale::shopPanel.field(args,n);
        checkout.transition();events.field(args,n);return;
    }
    if(index==4){events.peek(args,n,out);return;}
    if(index>=4)return;
    ++calls[index];
    if(index==0&&args&&out&&n>0){
        lastModel.store((U(uint32_t(args[0]))<<32)|uint32_t(out[0]));
        if(salesLive){
            salvage::counter.model(uint32_t(args[0]),uint32_t(out[0]));
            resale::shopPanel.identify(uint32_t(args[0]),uint32_t(out[0]));
        }
    }
}
// Default play never registers a vehicle sale or sale lookup watch.
// Attach both or neither. Change watches from tick, outside any callback.
void saleWatches(bool requested,bool force=false){
    static bool previous=false,waiting=false;
    if(requested==previous&&!force){waiting=false;return;}
    auto& counter=salvage::counter;
    auto& panel=resale::shopPanel;
    auto& app=registry::app;
    if(!force&&!requested&&salesLive&&
       (counter.dialog||(panel.nativeReview&&panel.confirm)||app.sent)){
        if(!waiting)show("Finish the sale or go back first.");
        waiting=true;return;
    }
    previous=requested;waiting=false;
    const auto& w=api->native_watch;
    if(!w.watch||!w.unwatch)return;
    if(requested){
        pengvin_native_watch_desc_t lookup{sizeof(lookup),salvage::lookup,nullptr,
            +[](uintptr_t i,U h,const U* a,uint32_t n,const U* out){
                if(!salesLive)return;
                salvage::read(i,h,a,n,out);resale::shopPanel.lookup(a,n,out);
            },54};
        pengvin_native_watch_desc_t sell{sizeof(sell),salvage::sell,
            +[](uintptr_t i,U h,const U* a,uint32_t n,U* out){
                return salesLive&&(salvage::sale(i,h,a,n,out)||resale::shopPanel.pay(a,n,out));
            },nullptr,55};
        salvage::readWatch=w.watch(w.ctx,&lookup);
        if(salvage::readWatch)salvage::sellWatch=w.watch(w.ctx,&sell);
        if(salvage::readWatch&&salvage::sellWatch){
            salesLive=true;perf.note("SaleV2 menu sales enabled");return;
        }
        show("Game sale prices in use.");
    }
    salesLive=false;
    if(salvage::sellWatch)w.unwatch(w.ctx,salvage::sellWatch);
    if(salvage::readWatch)w.unwatch(w.ctx,salvage::readWatch);
    salvage::sellWatch=salvage::readWatch=0;
    counter={};panel={};
    if(!app.sent)app.stopSelection();
    if(!force)perf.note("SaleV2 game sales restored");
}
void watches(bool install){
    const auto& w=api->native_watch;
    if(!w.watch||!w.unwatch)return;
    auto group=[&](unsigned n,const U* ids,U* slots,uintptr_t base,auto pre,auto post){
        for(unsigned i=0;i<n;++i){
            if(install){
                pengvin_native_watch_desc_t d{sizeof(d),ids[i],pre,post,i+base};
                slots[i]=w.watch(w.ctx,&d);
            }else if(slots[i]){
                w.unwatch(w.ctx,slots[i]);slots[i]=0;
            }
        }
    };
    group(1,&membership::registration,&membership::handle,52,membership::observe,nullptr);
    if(!install)saleWatches(false,true);
    group(3,garageList::lookups,garageList::handles,41,garageList::before,garageList::after);
    group(3,delivery::hooks,delivery::handles,38,delivery::apply,
        [](uintptr_t i,U hash,const U* args,uint32_t n,const U* out){
            joey::vehicle(i,hash,args,n,out);dealer::observeGrant(i,hash,args,n,out);
        });
    group(1,&joey::kept,&joey::handle,53,nullptr,joey::vehicle);
    group(shop::count,shop::native,shop::handles,28,
        +[](uintptr_t i,U h,const U* a,uint32_t n,U* out){
            if(i==29&&salesLive){salvage::counter.caption(a,n);resale::shopPanel.review(a,n);}
            return shop::pre(i,h,a,n,out);
        },
        +[](uintptr_t i,U h,const U* a,uint32_t n,const U* out){
            if(i==29)salvage::counter.restore(a,n);
            if(i==29&&salesLive)resale::shopPanel.caption(a,n,out);
            shop::row::localized(i,h,a,n,out);
        });
    group(shop::row::count,shop::row::calls,shop::row::handles,44,shop::row::before,nullptr);
    group(1,&standardFee::kitQuery,&standardFee::kitHandle,56,nullptr,
        +[](uintptr_t,U,const U* a,uint32_t n,const U* out){standardFee::state.kit(a,out,n);});
    group(purchase::count,purchase::commits,purchase::handles,6,
        +[](uintptr_t i,U h,const U* a,uint32_t n,U* out){
            if(i==7&&standardFee::state.commit(a,n,out))return true;
            return purchase::check(i-6,h,a,n,out);
        },+[](uintptr_t i,U,const U*,uint32_t,const U*){if(i==7)standardFee::state.restore();});
    group(route::Count,route::names,route::handles,10,
        +[](uintptr_t i,U h,const U* a,uint32_t n,U* out){return route::before(i-10,h,a,n,out);},
        +[](uintptr_t i,U h,const U* a,uint32_t n,const U* out){
            if((i==10+route::CostIndex||i==10+route::ShopCost)&&route::handles[route::CostIndex]&&route::handles[route::ShopCost])
                standardFee::state.quote(a,n,out);
            route::after(i-10,h,a,n,out);
        });
    static U navHandles[3]{};
    static constexpr U nav[]={0xfa1dbfbd03c82a74,0x60c8b2411c930723,0x0b7137c67175dc96};
    group(3,nav,navHandles,25,
        +[](uintptr_t,U,const U*,uint32_t,U*){if(tracking&&!session::stale())checkout.transition();return false;},nullptr);
    for(unsigned i=0;i<6;++i){
        if(install){
            pengvin_native_watch_desc_t desc{sizeof(desc),hashes[i],nullptr,observe,i};
            handles[i]=w.watch(w.ctx,&desc);
        }else if(handles[i]){
            w.unwatch(w.ctx,handles[i]);handles[i]=0;
        }
    }
}
void report(uint32_t frame,bool force=false){
    if(!force&&elapsed<reportAt)return;
    reportAt=elapsed+1;
    unsigned count[4]{};
    for(int i=0;i<4;i++)count[i]=calls[i].exchange(0);
    if(!count[0]&&!count[1]&&!count[2]&&!count[3])return;
    U value=lastModel.exchange(0);
    char line[192];
    std::snprintf(line,sizeof line,"ServiceV2 frame=%u key_calls=%u last_item=%08x last_model=%08x fixed=%u part=%u inventory_remove=%u",
        frame,count[0],uint32_t(value>>32),uint32_t(value),count[1],count[2],count[3]);
    perf.note(line);
}
