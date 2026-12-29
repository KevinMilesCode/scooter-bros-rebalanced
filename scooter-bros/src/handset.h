#pragma once
// The original icon and vehicle selector handle discovery, unlocks and
// ownership. This page takes the place of the service screen on that phone.
nicknames::Cache labels;
nicknames::Name vehicleName(const fleet::Vehicle* vehicle){
    if(!vehicle)return {};
    return labels.read(vehicle->setup.nameFirst(),vehicle->setup.nameSecond());
}
nicknames::Name serviceName(scooter::Identity id);
const char* titleLabel(const fleet::Vehicle& vehicle);
struct Handset {
    std::atomic<uint64_t> target{};
    uint64_t handle=0,painted=0;
    uint32_t serial=0;
    bool focused=true;
    unsigned serviceRow=0;
    uint32_t renaming=0;
    bool namePageSeen=false;
    scooter::Identity entered{};
    const fleet::Vehicle* (*serviceVehicle)(scooter::Identity)=nullptr;
    struct SelectedTitle {
        fleet::Vehicle vehicle{};
        uint64_t epoch=UINT64_MAX;
        const char* text=nullptr;
        const char* read(const fleet::Vehicle* selected,scooter::Identity id){
            if(!selected||!selected->matches(id)||session::stale()){*this={};return nullptr;}
            if(epoch!=session::applied||!vehicle.same(*selected)){
                vehicle=*selected;epoch=session::applied;text=titleLabel(vehicle);
            }
            return text;
        }
    } selectedTitle,rowTitles[5];
    void highlight(unsigned row){
        serviceRow=row;focused=row==0;remaining=0;
    }
    void enterService(scooter::Identity vehicle){
        // Each new detail page starts on Request, including refused cars.
        // The name picker is a subpage, so returning from it is different.
        entered=vehicle;renaming=0;namePageSeen=false;highlight(0);
    }
    bool sameVehicle(const scooter::Identity& vehicle)const{
        return entered.valid()&&entered.serial==vehicle.serial&&entered.model==vehicle.model&&
            entered.variant==vehicle.variant&&entered.saveKey==vehicle.saveKey;
    }
    invoice::Bill previous{};
    invoice::Pixel pixels[invoice::width*invoice::height]{};
    void start(){
        const auto& s=api->screens;
        if(handle||!s.watch||!s.unwatch||!s.paint)return;
        // Follow PengVIn's phone target identification. No image is retained.
        pengvin_screen_watcher_t w{sizeof(w),512,1024,0,0,4,4,33,
          [](uintptr_t self,uint64_t id,const uint8_t*,size_t){
              uint64_t none=0;
              reinterpret_cast<Handset*>(self)->target.compare_exchange_strong(none,id);
          }};
        handle=s.watch(s.ctx,&w,reinterpret_cast<uintptr_t>(this));
    }
    void hide(){
        if(painted){
            pengvin_screen_paint_t p{};p.size=sizeof p;p.screen=painted;
            api->screens.paint(api->screens.ctx,handle,&p);
        }
        painted=0;serial=0;previous={};focused=true;selectedTitle={};for(auto& t:rowTitles)t={};
    }
    void stop(){
        hide();
        if(handle){api->screens.unwatch(api->screens.ctx,handle);labels={};}
        handle=0;target.store(0);renaming=0;serviceRow=0;entered={};namePageSeen=false;
    }
    bool display(uint32_t record,invoice::Bill bill){
        const auto screen=target.load();
        if(!screen||!handle)return false;
        if(bill.state!=invoice::picker)bill.titleStatus=nullptr;
        if(focus.onService()&&focus.identity().serial==record){
            if(bill.state!=invoice::sending){
                const auto id=focus.identity();
                bill.nick=serviceName(id);
                const fleet::Vehicle* registered=nullptr;
                if(id.valid()&&garageList::list.open)
                    registered=garageList::list.registration(id.model,id,bill.loaded);
                const auto* reviewed=id.valid()&&serviceVehicle?serviceVehicle(id):nullptr;
                bill.titleStatus=selectedTitle.read(reviewed?reviewed:registered,id);
            }
            bill.owner=scooter::designation(focus.field(0xd4/4));
            if(renaming==record&&namePageSeen){highlight(3);renaming=0;namePageSeen=false;}
            bill.actions=sameVehicle(focus.identity())&&focus.field(0x144/4)==0&&focus.field(0x14c/4)==1&&
                bill.state!=invoice::preview&&bill.state!=invoice::sending;
            if(bill.actions){
                bill.actionRow=serviceRow;
                bill.focused=serviceRow==0&&bill.focused;
            }
        }
        auto picture=portraits::cache.get(bill.list.model);
        bill.list.hasPhoto=bool(picture);
        if(bill.state==invoice::picker){
            auto& list=garageList::list;
            if(!list.revealed){
                if(list.firstDraw<0){list.firstDraw=elapsed;list.firstRecord=record;}
                const double waited=elapsed-list.firstDraw;
                const bool photoReady=picture||!portraits::key(bill.list.model)||waited>=.30;
                // No timer on a ready list. A navigation event, absent assets
                // or slow/unavailable inventory must never hold up the picker.
                list.revealed=!record||!bill.count||!api->title_dir.len||record!=list.firstRecord||
                    (list.announced&&photoReady&&!labels.pending)||waited>=.65||!focus.listPage();
                bill.list.opening=!list.revealed;
                if(list.revealed){
                    char timing[96];
                    std::snprintf(timing,sizeof timing,"GarageListV4 visible_ms=%.0f badges=%u photo=%d",waited*1000,
                        list.inspected,int(!!picture));
                    perf.note(timing);
                }else if(painted==screen&&previous.state==invoice::picker&&previous.list.opening)return true;
            }
        }
        if(painted==screen&&serial==record&&previous.same(bill))return true;
        invoice::Canvas canvas;
        if(picture)canvas.portrait={const_cast<uint32_t*>(picture->bgra.data()),picture->width,picture->height};
        if(!canvas.render(pixels,bill)){hide();return false;}
        pengvin_screen_paint_t p{};
        p.size=sizeof p;p.screen=screen;p.width=512;p.height=1024;p.stride=2048;
        p.pixels=reinterpret_cast<const uint8_t*>(pixels);
        if(!api->screens.paint(api->screens.ctx,handle,&p)){hide();return false;}
        painted=screen;serial=record;previous=bill;
        char line[128];
        if(bill.list.opening)std::snprintf(line,sizeof line,"GarageListV4 opening");
        else if(bill.state==invoice::picker)
            std::snprintf(line,sizeof line,"VehiclePageV1 record=%u before_delivery=%u position=%u count=%u photo=%d unavailable=%d owner=%c cargo=%d named=%d",
                serial,bill.total(),bill.position,bill.count,int(bill.list.hasPhoto),int(bill.list.unavailable),
                bill.owner?bill.owner:'-',int(bill.loaded),int(!!bill.nick.text[0]));
        else std::snprintf(line,sizeof line,"ServicePageV1 record=%u total=%u state=%u selected=%d choices=%d only=%d action=%d named=%d",
            serial,bill.total(),unsigned(bill.state),int(bill.focused),int(bill.choices),int(bill.only),
            bill.actions?int(bill.actionRow):-1,int(!!bill.nick.text[0]));
        perf.note(line);
        return true;
    }
    bool selection(scooter::Identity id){
        auto& list=garageList::list;
        if(!id.valid()&&painted&&previous.state==invoice::picker&&list.skip(serial))return true;
        list.update(id);
        const unsigned n=list.displayed();
        const unsigned rawRow=list.cursor;
        const bool divider=rawRow==list.divider&&rawRow<list.count;
        const unsigned pos=n?std::min(n-1,list.logical(rawRow)):0;
        const bool valid=id.valid()&&n&&focus.count()==list.count&&rawRow<list.count&&list.rows[rawRow]==id.model;
        const auto modelId=valid?id.model:divider?0:list.rows[rawRow];
        auto* model=catalog(modelId);
        // A recent damage sample can match a twin with the same model and
        // preset. Defer its condition until the registration check in review.
        const bool twins=valid&&list.duplicates(modelId);
        const auto* last=valid&&!twins?recent.find(id):nullptr;
        auto raw=focus.field(0x120/4);
        auto tier=!valid?Damage::unknown:!raw?Damage::clean:last?last->tier:Damage::unknown;
        const auto section=focus.field(0x114/4);
        bool unavailable=!valid||!model||!scooter::requestAllowed(section,focus.field(0x130/4),0)||
            focus.field(0x15c/4)!=100||focus.field(0xfc/4)!=raw;
        auto q=pricing::preview(pricing::Location::available,tier,last?last->value:0,INT32_MAX,pricing::Member::standard,0);
        static constexpr const char* descriptions[]={"Condition unknown","No repairs needed","Minor damage","Moderate damage","Severe damage","Disabled vehicle","Totaled"};
        invoice::Bill bill{divider?"Your vehicles":model?model->title:"Vehicle",divider?"Select a vehicle to review":unavailable?"Unavailable for delivery":descriptions[unsigned(tier)],
            0,0,uint32_t(q.repair),uint32_t(q.fee),invoice::picker,true,n&&!divider?pos+1:0,n};
        auto& view=bill.list;
        if(twins)bill.vehicleId=id.serial;
        view.model=modelId;view.unavailable=unavailable;view.garage=valid&&section==2;
        view.top=n<=5||pos<3?0:std::min(n-5,pos-2);
        const fleet::Vehicle* selected=nullptr;
        for(unsigned i=0;i<5&&i+view.top<n;i++){
            const auto index=list.nativeRow(i+view.top);
            auto* other=catalog(list.rows[index]);
            if(other)view.names[i]=other->title;
            const bool active=valid&&rawRow==index;
            bool loaded=false;
            const auto identity=active?id:list.observed[index];
            auto* vehicle=list.registration(list.rows[index],identity,loaded);
            view.health[i]=index==rawRow&&!active?Damage::unknown:
                list.condition(vehicle,index);
            if(vehicle){
                view.nick[i]=vehicleName(vehicle);
                // registration() rejects ambiguous unvisited twins. Cache each
                // displayed row against its full registration and story epoch.
                auto& t=rowTitles[i];
                if(!session::stale()&&(t.epoch!=session::applied||!vehicle->same(t.vehicle))){
                    t.vehicle=*vehicle;t.epoch=session::applied;t.text=titleLabel(*vehicle);
                }
                if(!session::stale()&&(!active||vehicle->matches(id)))view.registrations[i]=t.text;
            }
            if(vehicle&&vehicle->site==fleet::Site::personal)
                view.owners[i]=scooter::designation(vehicle->setup.fields[4]);
            view.loaded[i]=loaded;
            if(active){
                selected=vehicle;
                bill.owner=view.owners[i]=scooter::designation(focus.field(0xd4/4));
                bill.loaded=loaded;
                bill.nick=view.nick[i];
                if(!unavailable)bill.condition=descriptions[unsigned(view.health[i])];
                if(vehicle&&vehicle->site==fleet::Site::impound){
                    bill.condition="Collect at impound lot";view.unavailable=true;
                }
            }
        }
        bill.titleStatus=selectedTitle.read(selected,id);
        focused=true;serviceRow=0;renaming=0;namePageSeen=false;
        const bool shown=display(valid?id.serial:0,bill);
        if(valid&&shown&&list.assembled&&list.warmed!=modelId){
            list.warmed=modelId;
            uint64_t models[4]{};unsigned size=0;
            for(unsigned gap:{1u,2u}){
                if(pos+gap<n)models[size++]=list.rows[list.nativeRow(pos+gap)];
                if(pos>=gap)models[size++]=list.rows[list.nativeRow(pos-gap)];
            }
            portraits::cache.neighbors(models,size);
        }
        if(valid&&shown)list.remember(id);
        else list.lastRecord=0;
        return shown;
    }
    bool unavailable(scooter::Identity id){
        const auto* car=catalog(id.model);
        return display(id.serial,{car?car->title:"Vehicle","Choose another car or location.",0,0,0,0,invoice::invalid,false});
    }
    bool offers(uint32_t record,uint32_t total)const{
        return painted&&serial==record&&focused&&previous.focused&&
            previous.state==invoice::available&&previous.total()==total;
    }
} handset;
