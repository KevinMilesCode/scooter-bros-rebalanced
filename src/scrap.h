#pragma once
// The shop has separate paths for the displayed offer and the sale.
// Keep its list, controls and final Yes/No. Only a witnessed, matching
// total loss can substitute the normal inventory sale at that last step.
namespace salvage {
using namespace fleet;
constexpr U lookup=0x4fc0409efda5e4e0ULL,sell=0xba84388f35c64927ULL;
U readWatch=0,sellWatch=0;
struct Sale {
    U type;
    Word reason,source,store;
    Guid guid;
    Word spec,quantity,kind,account;
};
static_assert(offsetof(Sale,guid)==20&&offsetof(Sale,account)==48);
struct Evidence {
    Word owner=0,variant=0,spec=0;
    Guid guid{};
    Setup config{};
    bool same(const Evidence& x)const{
        return owner&&owner==x.owner&&guid==x.guid&&variant==x.variant&&spec==x.spec&&
            !std::memcmp(&config,&x.config,sizeof config);
    }
    bool matches(const Vehicle& x)const{
        return x.inventory==owner&&x.row.guid==guid&&x.row.item==spec&&x.ordinaryGarage()&&
            !std::memcmp(&config,&x.setup,sizeof config);
    }
};
bool witness(Word owner,Guid guid,Evidence& target){
    target={};
    if(!guid.valid()||!owner||recent.owner!=owner)return false;
    for(const auto& row:recent.rows){
        const auto& c=row.car;
        if(!c.link.matches(owner,guid.words))continue;
        const auto* model=catalog(c.model);
        if(target.owner||!c.linked()||!model||!model->spec||!c.item||c.owner!=owner||
           c.tier!=Damage::totaled||elapsed<row.time||elapsed-row.time>300)return false;
        target={owner,c.item,model->spec,guid,{}};
    }
    return target.owner!=0;
}
struct Counter {
    Evidence latest{},selected{};
    Word name=0;
    double seen=-1,named=-1,selectedRead=-1,until=0;
    bool dialog=false,shown=false,armed=false,submitting=false,verified=false;
    bool prepared=false,backHeld=false,watching=false;
    const char* blocked=nullptr;
    U temporary=0;
    Word old=0,substitute=0;
    void clear(){
        if(selected.owner&&!registry::app.sent)registry::app.stopSelection();
        selected={};dialog=shown=armed=verified=prepared=false;blocked=nullptr;until=0;
        selectedRead=-1;
    }
    bool available()const{
        return session::handle&&readWatch&&sellWatch&&!session::stale()&&
            !focus.bound()&&salesEnabled()&&!shop::garage.open()&&
            api->draw2d.rect&&api->draw2d.text&&api->memory_ext.output_size&&
            !registry::app.sent&&!registry::app.uncertain;
    }
    void sample(const U* a,Word n,const U* out){
        if(submitting||!recent.owner||(!watching&&!selected.owner))return;
        seen=-1;latest={};
        Guid id{};
        if(!a||n!=2||!out||!out[0]||Word(a[0])!=recent.owner||session::stale()||
           !readTitle(a[1],&id,sizeof id)||!witness(Word(a[0]),id,latest))return;
        auto& cfg=latest.config;
        if(!readTitle(out[0],&cfg,sizeof cfg)||!cfg.repair()||!cfg.key()||!cfg.serial()||
           !cfg.property()||!cfg.parking()||(cfg.fields[9]!=0x4020&&cfg.fields[9]!=0x20))return;
        seen=elapsed;
        // The game also reads unrelated inventory entries while it builds
        // the review. Only retain proof for the selected registration.
        if(selected.same(latest))selectedRead=elapsed;
    }
    void model(Word item,Word title){
        name=seen==elapsed&&latest.variant==item?title:0;
    }
    // This is a transient number passed to the localization formatter.
    // Never edit inventory, item pricing, wallet or save data here.
    void number(U p,Word amount=250,Word expected=0){
        U args[8]{};
        if(temporary||!api->memory.write||!stockdb::region(p,sizeof args)||
           !readTitle(p,args,sizeof args)||args[1]!=0x100000001ULL||args[2]!=0x100000008ULL||
           args[5]!=p+48||!args[6]||!args[7]||args[7]>999999999)return;
        if(!amount||(expected&&args[7]!=expected))return;
        substitute=amount;
        old=Word(args[7]);
        if(api->memory.write(p+56,reinterpret_cast<const uint8_t*>(&amount),4))temporary=p+56;
    }
    void restore(const U* a,Word n){
        if(!temporary||!a||n!=3||a[2]+56!=temporary)return;
        Word value=0;const auto p=temporary;temporary=0;
        if(readTitle(p,&value,4)&&value==substitute&&api->memory.write)
            api->memory.write(p,reinterpret_cast<const uint8_t*>(&old),4);
    }
    void caption(const U* a,Word n){
        if(!a||n!=3||submitting||(!selected.owner&&seen!=elapsed)||session::stale())return;
        const Word key=Word(a[1]);
        if(key==0x92d27ca9||key==0x84092ebc){clear();named=-1;return;}
        if(key==0x8170a174){
            Word title=0;
            if(seen==elapsed&&name&&a[2]&&readTitle(a[2]+56,&title,4)&&title==name)named=elapsed;
            else {named=-1;if(!dialog)clear();}
            name=0;
            return;
        }
        if(Word(a[0])!=0xfa0954f4)return;
        if(key==0x6a8b506d){
            if(seen!=elapsed||named!=elapsed||!available()){clear();return;}
            if(!selected.same(latest)){
                clear();selected=latest;
                auto& app=registry::app;
                app.start();app.character=invoke(0x6471F11FF69D8A77).data;
                if(!app.character.valid()||!app.scan.startAll(selected.owner,app.reader.root(selected.owner)))
                    blocked="Storage unavailable";
                perf.note("ScrapV1 matched garage selection");
            }
            selectedRead=elapsed;named=-1;until=elapsed+120;dialog=armed=false;
        }else if(key==0x208b8757&&selected.owner){
            if(!available()||selectedRead!=elapsed||!shown){
                perf.note(!shown?"ScrapV1 offer unseen":selectedRead!=elapsed?
                    "ScrapV1 missing selected lookup":"ScrapV1 shop no longer active");
                clear();return;
            }
            dialog=true;armed=shown=false;named=-1;until=elapsed+120;
            number(a[2]);perf.note(temporary?"ScrapV1 native $250 review":"ScrapV1 alternate $250 review");
        }else if(key==0x04a5fc18&&dialog){
            armed=named==elapsed&&selectedRead==elapsed;
            perf.note(armed?"ScrapV1 matched final warning":"ScrapV1 warning did not match");
        }
    }
    void prepare(){
        if(blocked||prepared)return;
        auto& app=registry::app;
        auto& scan=app.scan;
        if(scan.ongoing())scan.advance(app.reader,app.reader.current(),20);
        if(scan.ongoing())return;
        app.original=scan.roster;
        auto* exact=app.original.find(selected.guid);
        if(!app.original.ready()||!exact||!selected.matches(*exact)){
            blocked="Check the registration";return;
        }
        app.car=*exact;
        app.scrap=true;
        blocked=app.check(app.parts);
        prepared=!blocked;
        perf.note(blocked?blocked:"ScrapV1 cargo and vehicle verified");
    }
    void draw(){
        auto& d=api->draw2d;
        Word w=0,h=0;api->memory_ext.output_size(api->memory_ext.ctx,&w,&h);
        if(!w||!h)return;
        const float s=std::min(w/1280.f,h/720.f);
        const float x=std::max(0.f,(w-1280*s)/2);
        const float y=dialog?h*.697f:h-160*s;
        const auto* model=registry::bySpec(selected.spec);
        if(!model)return;
        if(repairPanel::panel.scrap(model->title,dialog&&!armed?"Check the vehicle.":blocked,dialog,w,h)){
            shown=true;return;
        }
        auto label=[&](const char* t,float dy,float scale,Word col){
            d.text(d.ctx,{reinterpret_cast<const uint8_t*>(t),std::strlen(t)},x+(dialog?44:22)*s,
                   y+dy*s,scale*s,col,0);
        };
        // Leave the game's warning about permanent loss and native Yes/No intact.
        d.rect(d.ctx,dialog?0:x,y,dialog?float(w):384*s,dialog?109*s:149*s,0x20212dff);
        d.rect(d.ctx,x,y,4*s,dialog?109*s:149*s,0xba9affff);
        if(dialog){
            label("TOTALED    /    SCRAP VALUE ONLY",15,1.04f,0xc6a9ffff);
            label(blocked||!armed?"SALE UNAVAILABLE":"SCRAP FOR $250?",51,1.85f,0xffffffff);
        }else{
            label("TOTALED",12,1.03f,0xc6a9ffff);
            label(blocked?"Sale unavailable":"Scrap value   $250",43,1.38f,0xffffffff);
            label(model->title,82,1.01f,0xffffffff);
            label(blocked?blocked:"Too damaged for resale.",113,.92f,0xdedceaff);
        }
        shown=true;
    }
    void tick(){
        watching=false;
        if(recent.owner)for(const auto& e:recent.rows)
            if(e.car.tier==Damage::totaled&&e.car.linked()&&elapsed-e.time<=300){watching=true;break;}
        if(!selected.owner)return;
        if(elapsed>=until||!available()){perf.note("ScrapV1 shop selection expired");clear();return;}
        const bool back=shop::garage.cancelInput(),pressed=back&&!backHeld;
        backHeld=back;
        if(pressed){
            if(dialog){dialog=armed=shown=false;until=elapsed+120;return;}
            clear();return;
        }
        prepare();
        draw();
    }
    bool pay(const U* a,Word n,U* out){
        if(!a||n!=2||!out||!a[1]||submitting||!salesEnabled())return false;
        Sale sale{};
        if(!readTitle(a[1],&sale,sizeof sale))return false;
        auto& app=registry::app;
        const Word owner=Word(a[0]);
        const bool targeted=selected.owner&&owner==selected.owner&&sale.guid==selected.guid;
        // Seeing a wreck on the road is not evidence of a menu sale. A
        // dialogue sale may use the same native and the very same GUID.
        if(!targeted)return false;
        int32_t invalid=-1;
        readTitle(api->title_base+0xab3cd80,&invalid,4);
        out[0]=U(int64_t(invalid));
        auto refuse=[&](const char* why){
            clear();show("Sale canceled.");show("%s",why);return true;
        };
        U cls=0;
        if(!available()||!armed||!dialog||!shown||!prepared||blocked||elapsed>=until||
           !stockdb::region(sale.type,24)||!readTitle(sale.type+16,&cls,8)||cls!=0xef1c886300b87cd0ULL||
           sale.quantity!=1||sale.spec!=selected.spec||sale.reason!=0x644afcbe||
           sale.kind!=0xb5a20449||sale.account!=0x545aa73a||!selected.matches(app.car)||
           !app.wreck()||!app.scrap||!app.samePlayer()||!api->natives.on_script_thread())
            return refuse(blocked?blocked:"Check the scrap offer again.");
        if(app.room<250||elapsed-app.checked>1)return refuse("Check BuckMe capacity.");
        submitting=true;
        auto& scan=app.scan;
        scan.startAll(owner,app.original.root);
        for(unsigned i=0;i<16&&scan.ongoing();i++)scan.advance(app.reader,owner,32);
        registry::Attachments current{};
        const auto* exact=scan.roster.find(sale.guid);
        const bool ok=!scan.ongoing()&&exact&&app.car.same(*exact)&&app.original.consistent(scan.roster)&&
            !app.check(current)&&app.parts.same(current)&&app.samePlayer()&&!session::stale();
        if(!ok){submitting=false;return refuse("Storage changed. Review again.");}
        const bool sent=app.remove(out);
        submitting=false;
        if(!sent)return refuse("Removal unconfirmed. Check storage.");
        perf.note("ScrapV1 garage sale replaced once");
        clear();return true;
    }
} counter;
void read(uintptr_t,U,const U* a,Word n,const U* out){counter.sample(a,n,out);}
bool sale(uintptr_t,U,const U* a,Word n,U* out){return counter.pay(a,n,out);}
}
