#pragma once
// Native model lookups are made in the order of the Scooter Bros menu.
// A menu can have duplicate models, unavailable entries and row separators.
// None of the display-only IDs in this file authorize a Request.
namespace garageList {
constexpr U lookups[]={0x0ED48AFE8A2DE9E3,0x9226881282A84EA0,0x745232A5EAF4CDBF};
U handles[3]{};
constexpr unsigned limit=512;
// After delivery, opening the phone can resume the list without a tile
// selection. Its make/name pairs arrive before the first page sample.
// Only consume a fresh, complete batch after verifying a real list.
struct Opening {
    U pending=0,pairs[limit]{},items[limit]{};
    unsigned made=0,queried=0;
    double at=-1;
    void clear(){pending=made=queried=0;at=-1;}
    bool fresh()const{return at>=0&&elapsed>=at&&elapsed-at<1.5&&made;}
    void add(unsigned which,U model){
        if(elapsed-at>.18||elapsed<at)clear();
        at=elapsed;
        if(which==0)pending=model;
        else if(which==1){
            if(model==pending&&made<limit&&catalog(model)){
                pairs[made++]=model;
                if(made==2)remaining=0;
            }
            pending=0;
        }else if(which==2&&queried<limit)items[queried++]=model;
    }
} opening;
// Use a title control for taps. A simulated keyboard arrow changes
// the device hints for the whole game, even if the player uses a pad.
constexpr U setControl=0x045C4FA1175DA798,pressedControl=0x6A8DA5B50C5DE432;
constexpr uint32_t vertical[3][2]={{0xd2ee3b1e,0x82196002}, // phone
    {0x911cb09e,0x4403f97f},{0x6319db71,0x05ca7c52}}; // list, frontend
struct List {
    // One bounded, read-only scan per opening, independent of checkout.
    // Data here can add badges but can never authorize an order or sale.
    fleet::Search badges{};
    fleet::StorageCheck trunk{};
    unsigned inspected=0;
    double began=0;
    bool announced=false;
    bool revealed=false;
    double firstDraw=-1;
    uint32_t firstRecord=0;
    U warmed=0;
    bool cargo[fleet::Roster::limit]{};
    void refreshBadges(){
        badges={};trunk={};inspected=0;announced=false;began=elapsed;
        std::fill_n(cargo,fleet::Roster::limit,false);
    }
    void pollBadges(){
        if(!session::handle||session::stale())return;
        fleet::Reader reader;
        if(!badges.owner){
            const auto owner=reader.current();
            if(!owner||owner==UINT32_MAX||!badges.startAll(owner,reader.root(owner)))return;
        }
        if(badges.ongoing()){badges.advance(reader,reader.current(),24);return;}
        const auto& roster=badges.roster;
        if(!roster.ready()||inspected>=roster.size)return;
        if(!trunk.car.inventory)trunk.start(roster.cars[inspected]);
        trunk.advance(reader,reader.current(),24);
        if(trunk.done){
            cargo[inspected++]=trunk.state==fleet::Cargo::occupied;
            trunk={};
        }
    }
    const fleet::Vehicle* registration(U model,scooter::Identity selected,bool& loaded)const{
        loaded=false;
        const auto& roster=badges.roster;
        const auto* spec=catalog(model);
        if(!roster.ready()||!spec||(!selected.valid()&&duplicates(model)))return nullptr;
        const fleet::Vehicle* result=nullptr;
        for(unsigned i=0;i<roster.size;++i){
            auto& v=roster.cars[i];
            if(v.row.item!=spec->spec||(selected.valid()&&!v.matches(selected)))continue;
            if(result){loaded=false;return nullptr;}
            result=&v;loaded=cargo[i];
        }
        return result;
    }
    // Use only the roster and condition cache already collected. Matching
    // a model or a stock dollar amount alone cannot establish damage.
    Damage condition(const fleet::Vehicle* v,unsigned index)const{
        const auto& identity=observed[index];
        if(!v||!v->validPlace()||!v->setup.serial()||v->setup.serial()==UINT32_MAX||
           !v->setup.key()||v->setup.key()==UINT32_MAX||v->setup.repair()==UINT32_MAX)
            return Damage::unknown;
        // The phone can see new damage before the stored record updates.
        // Keep its last verified repair flag when the highlight moves away.
        const auto repair=identity.valid()?observedRepair[index]:v->setup.repair();
        if(repair==UINT32_MAX)return Damage::unknown;
        Damage measured=Damage::unknown;
        for(const auto& sample:recent.rows){
            const auto& car=sample.car;
            if(sample.time>elapsed||elapsed-sample.time>300||!car.linked()||
               !car.link.matches(v->inventory,v->row.guid.words))continue;
            if(car.model!=rows[index]||(identity.valid()&&car.item!=identity.variant)||
               car.tier==Damage::unknown||(measured!=Damage::unknown&&car.tier!=measured))
                return Damage::unknown;
            measured=car.tier;
        }
        // Never label a car healthy while a repair or a contrary reading
        // is present. The title can update its two records on different ticks.
        if(repair)return measured==Damage::clean?Damage::unknown:measured;
        if(v->setup.repair()||(measured!=Damage::unknown&&measured!=Damage::clean))
            return Damage::unknown;
        return Damage::clean;
    }
    U pending=0;
    U pairs[limit]{},items[limit]{},seen[limit]{},rows[limit]{};
    // Keep the observed identity only for this list, so two copies of
    // the same model can retain different names once each has had focus.
    scooter::Identity observed[limit]{};
    uint32_t observedRepair[limit]{}; // read only while observed[i] is valid
    unsigned count=0,made=0,queried=0,cursor=0,known=0;
    unsigned hover=limit,divider=limit;
    unsigned displayed()const{return count-unsigned(divider<count);}
    bool duplicates(U id)const{
        return id&&std::count(rows,rows+count,id)>1;
    }
    unsigned logical(unsigned raw)const{return raw-unsigned(raw>divider);}
    unsigned nativeRow(unsigned row)const{return row+unsigned(row>=divider);}
    double captureUntil=0;
    bool assembled=false,open=false;
    void enter(bool resume=false){
        *this={};open=true;began=elapsed;captureUntil=elapsed+2;
        if(resume&&opening.fresh()&&!opening.pending&&
            (opening.made==focus.count()||opening.made+1==focus.count())){
            made=opening.made;queried=opening.queried;
            std::copy_n(opening.pairs,made,pairs);
            std::copy_n(opening.items,queried,items);
        }
        opening.clear();
    }
    void move(unsigned index,unsigned key){
        if(open&&index<=key&&key<limit)hover=key;
    }
    void record(unsigned which,U model){
        if(!model||model==UINT64_MAX)return;
        if(!open){
            if(useApp())opening.add(which,model);
            return;
        }
        if(elapsed>=captureUntil)return;
        if(which==0)pending=model;
        else if(which==1){
            if(model==pending&&made<limit)pairs[made++]=model;
            pending=0;
        }else if(which==2&&queried<limit)items[queried++]=model;
    }
    bool reconcile(unsigned n,unsigned pos,U selected,const U* models,unsigned size){
        if(size<n||pos>=n||!selected)return false;
        const U* chosen=nullptr;
        for(unsigned j=0;j+n<=size;j++){
            if(models[j+pos]!=selected)continue;
            bool match=true;
            for(unsigned k=0;k<n;k++)if(seen[k]&&seen[k]!=models[j+k]){match=false;break;}
            if(!match)continue;
            if(chosen&&std::memcmp(chosen,models+j,n*sizeof(U)))return false;
            chosen=models+j;
        }
        if(!chosen)return false;
        std::memcpy(rows,chosen,n*sizeof(U));return true;
    }
    // The native list can contain one non-car row between groups. The
    // item queries cover the trailing group, and all real models have
    // a make/label pair. Keep raw offsets for validation and checkout.
    bool separated(unsigned n,unsigned pos,U selected){
        if(made+1!=n||!queried||queried>=made||pending)return false;
        const unsigned split=made-queried;
        if(pos==split||seen[split])return false;
        for(unsigned i=0;i<queried;i++)if(items[i]!=pairs[split+i])return false;
        for(unsigned i=0;i<made;i++){
            const unsigned raw=i+unsigned(i>=split);
            if(!catalog(pairs[i])||(raw==pos&&pairs[i]!=selected)||
               (seen[raw]&&seen[raw]!=pairs[i]))return false;
        }
        divider=split;rows[split]=0;
        for(unsigned i=0;i<made;i++)rows[nativeRow(i)]=pairs[i];
        return true;
    }
    // Only an empty record between the two confirmed model groups
    // qualifies. The title can clear area/count while on this separator.
    U table=0;
    unsigned from=limit,lastRecord=0;
    bool sent=false,neutral=false;
    unsigned scheme=0;
    // Read the title only on an actual pad or arrow edge in the
    // two groups adjacent to this separator. Never simulate Accept.
    unsigned priorDirection=0;
    bool fast(){
        if(!open||!assembled||divider>=count||!focus.listPage()||!lastRecord)return false;
        if(deadline>0)return elapsed<deadline;
        if(from+1!=divider&&from!=divider+1)return false;
        auto& in=api->input;
        pengvin_pad_t pad{};
        unsigned b=in.pad_state&&in.pad_state(0,&pad)?pad.buttons:0;
        auto key=[&](uint8_t k){return in.is_key_down&&in.is_key_down(k);};
        bool down=(b&PENGVIN_PAD_DPAD_DOWN)||key(PENGVIN_VK_DOWN);
        bool up=(b&PENGVIN_PAD_DPAD_UP)||key(PENGVIN_VK_UP);
        unsigned direction=up==down?0:up?1:2;
        if(direction&&direction!=priorDirection&&api->natives.exists&&api->natives.exists(pressedControl)){
            for(unsigned i=0;i<3;i++)if(invoke(pressedControl,{0,vertical[i][down]}).yes()){
                scheme=i;break;
            }
        }
        bool moving=direction||priorDirection;
        priorDirection=direction;
        return moving;
    }
    double deadline=0;
    static U currentList(){return U(focus.field(0xc0/4))|(U(focus.field(0xc4/4))<<32);}
    void remember(scooter::Identity id){
        sent=neutral=false;deadline=0;
        table=currentList();from=cursor;lastRecord=id.serial;
    }
    bool skip(uint32_t paintedRecord){
        const auto& input=api->input;
        if(!lastRecord||paintedRecord!=lastRecord||!open||!assembled||!focus.listPage()||
            !divider||divider+1>=count||known+1!=count||from>=count||!table||currentList()!=table||
            (from+1!=divider&&divider+1!=from)||!rows[from]||session::stale()||
            (input.window_focused&&!input.window_focused()))return false;
        const auto serial=focus.field(0xd0/4);
        const U model=U(focus.field(0xe8/4))|(U(focus.field(0xec/4))<<32);
        if((serial&&serial!=UINT32_MAX)||(model&&model!=UINT64_MAX))return false;
        if(focus.count()&&(focus.count()!=count||focus.field(0x118/4)!=divider))return false;
        uint32_t actual=0;
        if(!stored::valid(table,0x14)||!readTitle(table+0x10,&actual,4)||actual!=count)return false;
        if(!deadline)deadline=elapsed+.4;
        if(elapsed>=deadline)return false;
        if(sent)return true;
        bool down=from<divider;
        auto key=[&](uint8_t k){return input.is_key_down&&input.is_key_down(k);};
        pengvin_pad_t pad{};
        unsigned b=input.pad_state&&input.pad_state(0,&pad)?pad.buttons:0;
        unsigned same=down?PENGVIN_PAD_DPAD_DOWN:PENGVIN_PAD_DPAD_UP;
        if((b&~same)||key(down?PENGVIN_VK_UP:PENGVIN_VK_DOWN)||key(PENGVIN_VK_ESCAPE)||
           key(PENGVIN_VK_RETURN)||key(PENGVIN_VK_BACK))return false;
        // When the button is down, give only the title a neutral
        // frame. The very next frame can see the same physical input
        // again. No wait for release and no cross-device translation.
        const auto direction=down?PENGVIN_VK_DOWN:PENGVIN_VK_UP;
        if((b&same)||key(direction)){
            if(!neutral){
                neutral=true;
                if(b&same){
                    if(!input.block_title)return false;
                    input.block_title(input.ctx,PENGVIN_BLOCK_PAD_NAV);
                }else{
                    const auto& ext=api->input_ext;
                    if(!ext.block_key)return false;
                    ext.block_key(ext.ctx,direction);
                }
                perf.note("GarageListV3 one neutral frame");
                return true;
            }
            sent=true;
            perf.note(down?"GarageListV3 held down":"GarageListV3 held up");
            return true;
        }
        if(!api->natives.exists||!api->natives.exists(setControl))return false;
        sent=true;
        const bool ran=invoke(setControl,{0,vertical[scheme][down],0x3f800000u}).yes();
        char detail[96];
        std::snprintf(detail,sizeof detail,"GarageListV3 tap=%s scheme=%u accepted=%d",
            down?"down":"up",scheme,int(ran));
        perf.note(detail);
        return ran;
    }
    void update(scooter::Identity id){
        if(!open)enter(true);
        unsigned n=focus.count(),pos=focus.field(0x118/4);
        if(!n||n>limit)return;
        if(count&&count!=n){
            std::fill_n(observed,limit,scooter::Identity{});
            std::fill_n(seen,limit,U(0));std::fill_n(rows,limit,U(0));assembled=false;divider=limit;known=0;
        }
        count=n;
        if(hover<n&&id.valid()&&((assembled&&rows[hover]==id.model&&(pos>=n||rows[pos]!=id.model))||
           (made==n&&pairs[hover]==id.model&&(pos>=n||pairs[pos]!=id.model))))pos=hover;
        if(pos>=n||!id.valid()){
            if(divider<n)cursor=divider;
            else if(hover<n)cursor=hover;
            else if(cursor>=n)cursor=0;
            return;
        }
        cursor=pos;
        if(assembled&&rows[pos]!=id.model){
            std::fill_n(observed,limit,scooter::Identity{});
            assembled=false;divider=limit;
            std::fill_n(rows,limit,U(0));
        }
        if(observed[pos].valid()&&(observed[pos].serial!=id.serial||
           observed[pos].saveKey!=id.saveKey||observed[pos].model!=id.model))
            std::fill_n(observed,limit,scooter::Identity{});
        if(observed[pos].serial!=id.serial){
            for(unsigned i=0;i<n;i++)if(observed[i].serial==id.serial)observed[i]={};
        }
        observed[pos]=id;
        const auto repair=focus.field(0x120/4);
        observedRepair[pos]=focus.field(0xfc/4)==repair?repair:UINT32_MAX;
        seen[pos]=id.model;
        if(!assembled){
            if(separated(n,pos,id.model)||focus.models(readTitle,rows,n))assembled=true;
            else if(reconcile(n,pos,id.model,pairs,made)||reconcile(n,pos,id.model,items,queried))
                assembled=true;
        }
        if(!assembled)for(unsigned i=0;i<n;++i)rows[i]=seen[i];
        unsigned ready=0;
        for(unsigned i=0;i<n;i++)ready+=!!catalog(rows[i]);
        if(known!=ready){
            known=ready;
            char line[144];
            std::snprintf(line,sizeof line,"GarageListV1 rows=%u names=%u pairs=%u items=%u selected=%u displayed=%u",
                n,known,made,queried,cursor,displayed());
            perf.note(line);
        }
    }
} list;
bool before(uintptr_t i,U hash,const U* args,uint32_t n,U*){
    if(i>=41&&i<=42&&hash==lookups[i-41]&&args&&n==1&&!session::stale())
        list.record(unsigned(i-41),args[0]);
    return false;
}
void after(uintptr_t i,U hash,const U*,uint32_t n,const U* out){
    if(i==43&&hash==lookups[2]&&n==1&&out&&!session::stale())list.record(2,*out);
}
}
