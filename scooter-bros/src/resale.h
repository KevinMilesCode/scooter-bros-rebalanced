#pragma once
// Follow the active description panel, not the number of times the player
// has pressed Up or Down. Every change, including an empty slot, invalidates
// the previous approval. The game owns both the list and its selection.
namespace resale {
using namespace fleet;
using Stage=repairPanel::Stage;
constexpr Word bonusLock=0x29bae75f,sellLabel=0xce31dd5d;
struct Record {
    Word owner=0,variant=0,modelName=0;
    Guid id{};
    Setup fields{};
    double readAt=-1;
    bool matches(const Vehicle& vehicle)const{
        return owner&&vehicle.inventory==owner&&id==vehicle.row.guid&&
            fields.serial()&&fields.key()&&!std::memcmp(&fields,&vehicle.setup,sizeof fields);
    }
};
struct Detail {
    Word title,reserved;
    U caption;
    Word gap[8];
    Word available,price,unused,visible,display;
    Word gap2[3];
    Word reasonVisible,pad;
    U icon;
    Word showIcon,reason,label,other;
    U location;
};
static_assert(offsetof(Detail,price)==0x34&&offsetof(Detail,label)==0x68&&offsetof(Detail,location)==0x70);

inline bool read(U p,Detail& d){
    return stockdb::region(p,sizeof d)&&readTitle(p,&d,sizeof d)&&!d.reserved&&d.price<=100000000;
}
struct Shop {
    Record current{},candidate{},selected{};
    Detail data{};
    U menu=0,text=0,nextMenu=0;
    double until=0,named=-1,updated=-1,matchedRead=-1;
    bool own=false,confirm=false,shown=false,checked=false;
    bool observed=false,warned=false,servicing=false,nativeReview=false,returning=false;
    const char* error=nullptr;
    pricing::Offer offer{};
    const ModelSpec* model=nullptr;
    bool listening()const{return until>elapsed&&!session::stale()&&!focus.bound();}
    void lookup(const U* a,Word n,const U* o){
        if(!listening()||servicing)return;
        current={};
        if(!a||n!=2||!o||!o[0]||!Word(a[0])||!readTitle(a[1],&current.id,sizeof(Guid))||
           !current.id.valid()||!readTitle(o[0],&current.fields,sizeof(Setup))||
           !current.fields.serial()||!current.fields.key())return;
        current.owner=Word(a[0]);current.readAt=elapsed;
        // Unrelated lookups follow the selected one before the title
        // formats its review. Retain evidence only for the exact car.
        if(own&&current.id==selected.id)
            matchedRead=current.matches(registry::app.car)?elapsed:-1;
    }
    void identify(Word variant,Word title){
        if(current.owner&&current.readAt==elapsed){current.variant=variant;current.modelName=title;}
    }
    void caption(const U* a,Word n,const U* o){
        if(!a||n!=3||!o||!o[0]||session::stale()||servicing)return;
        Word id=Word(a[1]);
        if(id==0x208b8757&&own){nativeReview=true;return;}
        if(id==0x92d27ca9&&salesEnabled()&&!focus.bound()){
            until=elapsed+600;updated=elapsed;current={};nextMenu=0;text=0;
        }
        if(!listening()||!(id==0x8170a174||id==0x84092ebc))return;
        Word title=0;
        // Named editions such as the Firebug use a localized nickname
        // directly. The game omits the intermediate model-name query.
        if(!current.owner||current.readAt!=elapsed||
           !readTitle(a[2]+(id==0x8170a174?56:80),&title,4)||!title||
           (current.modelName&&title!=current.modelName))return;
        text=o[0];candidate=current;named=elapsed;
    }

    // Bind only a fresh, localized vehicle title or the Services Sell
    // description. All sibling labels remain native and unmodified.
    void field(const U* args,Word n){
        if(!args||n!=1||!listening()||servicing)return;
        const U p=args[0];
        if(p<65536||p>=0x800000000000ULL)return;
        if(menu&&p>=menu&&p<=menu+0x70)updated=elapsed;
        U v{};
        if((p&7)||!readTitle(p,&v,8))return;
        if(v==sellLabel){
            nextMenu=p;candidate={};updated=elapsed;
        }else if(text&&v==text&&named==elapsed&&candidate.owner){
            nextMenu=p-8;updated=elapsed;text=0;
        }
    }
    bool isService(const Detail& d)const{
        return d.title==sellLabel&&!d.caption&&d.gap[4]==0x100&&d.gap[5]==0xda4ded45;
    }
    bool locked(const Detail& d)const{
        return d.label==bonusLock&&d.reasonVisible==1&&d.showIcon==1&&d.visible==1&&!d.available;
    }

    void reset(){
        matchedRead=-1;
        if(own&&!registry::app.sent&&!salvage::counter.selected.owner)registry::app.stopSelection();
        nativeReview=returning=own=shown=checked=confirm=false;warned=observed=false;menu=0;error=nullptr;offer={};model=nullptr;selected={};data={};
    }
    bool stable(){
        Detail copy{};
        return menu&&listening()&&read(menu,copy)&&!std::memcmp(&copy,&data,sizeof data)&&
            salesEnabled()&&!shop::garage.open()&&!registry::app.sent&&
            !registry::app.uncertain&&!salvage::counter.selected.owner;
    }
    const char* condition()const{
        switch(offer.condition){
            case Damage::cosmetic:return "Minor";
            case Damage::moderate:return "Moderate";
            case Damage::severe:return "Severe";
            case Damage::disabled:return "Disabling";
            default:return "";
        }
    }
    void draw(bool restricted){
        Word width=0,height=0;
        api->memory_ext.output_size(api->memory_ext.ctx,&width,&height);
        pengvin_pad_t pad{};unsigned device=0;
        if(api->input.pad_state&&api->input.pad_state(0,&pad)){
            device=api->input.pad_vendor?unsigned(api->input.pad_vendor(0)):0;
            if(!device)device=PENGVIN_PAD_VENDOR_XBOX;
        }
        shown=repairPanel::panel.sale({model->title,restricted?error:condition(),unsigned(offer.amount),
            offer.clean,offer.repair,int(offer.condition),restricted?Stage::refused:Stage::sell,
            device,locked(data),false},width,height);
    }

    bool begin(U at){
        auto& a=registry::app;
        reset();
        menu=at;
        U tag{};
        if(!at||!readTitle(at-8,&tag,8)||tag!=0x189b44d68ULL||!read(at,data)||!stable()||!data.price||
           !api->memory_ext.output_size||!api->input.block_title||!api->input_ext.block_key||
           !api->input.is_key_down||!api->natives.on_script_thread()||(locked(data)||data.available!=1))return false;
        if(isService(data)){
            Car active;
            if(!inspect(active)||!get(shop::Garage::stopped,active.car).yes())return false;
            auto link=VehicleLink::inspectLink(active.car);
            if(!link.known()||link.inventory!=active.owner)return false;
            selected.owner=active.owner;
            selected.id={{link.kind,link.group,link.high,link.low}};
            selected.variant=active.item;
            if(!selected.id.valid()||!a.reader.setup(active.owner,selected.id,selected.fields))return false;
        }else{
            if(!data.caption||!candidate.owner||candidate.readAt!=updated||
               (data.title&&data.title!=candidate.fields.serial())||
               (locked(data)&&data.title!=candidate.fields.serial())||
               (!candidate.modelName&&!data.location&&data.title!=candidate.fields.serial()))return false;
            selected=candidate;
        }
        own=true;a.start();a.character=invoke(0x6471F11FF69D8A77).data;
        if(!a.character.valid()||a.reader.current()!=selected.owner||
           !a.scan.startAll(selected.owner,a.reader.root(selected.owner)))return false;
        perf.note(isService(data)?"SaleV1 Services focus":"SaleV1 Stored focus");
        return true;
    }
    Damage health(const Vehicle& v){
        if(isService(data)){
            Car c;
            if(inspect(c)&&c.model==model->model&&c.item==selected.variant&&
               VehicleLink::inspectLink(c.car).matches(v.inventory,v.row.guid.words))return c.tier;
            return Damage::unknown;
        }
        if(!v.setup.repair())return Damage::clean;
        for(const auto& r:recent.rows){
            if(r.car.link.matches(v.inventory,v.row.guid.words)&&r.car.model==model->model&&
               r.car.owner==v.inventory&&r.time<=elapsed&&elapsed-r.time<=300)return r.car.tier;
        }
        return Damage::unknown;
    }
    bool ready(){
        auto& a=registry::app;
        a.scan.advance(a.reader,a.reader.current(),20);
        if(a.scan.ongoing())return true;
        a.original=a.scan.roster;
        auto* hit=a.original.find(selected.id);
        if(!a.original.ready()||!hit||!selected.matches(*hit)||!a.samePlayer()||
           !(model=registry::bySpec(hit->row.item)))return false;
        a.car=*hit;
        if(hit->site!=Site::personal&&!hit->ordinaryGarage())return false;
        const int stock=stockdb::listPrice(api->title_base,model->spec,readTitle,model->estimate);
        const auto tier=health(*hit);
        checked=true;
        const auto q=pricing::shopOffer(data.price,hit->setup.repair(),tier,stock,!isService(data));
        if(!q){error="Condition unverified. Inspect the vehicle.";return true;}
        offer=*q;
        if(tier==Damage::clean){perf.note("SaleV1 clean native offer");return true;}
        if(isService(data)||hit->site==Site::personal||hit->setup.fields[9]==0x870){
            error="Park this car and use Stored Vehicles.";return true;
        }
        a.salePrice=q->amount;

        error=a.check(a.parts);
        perf.note(error?error:"SaleV1 stored offer verified");
        return true;
    }
    // The game builds a separate confirmation from a fresh row lookup.
    // Keep its cancellation, warning text, driver and menu transitions.
    void review(const U* args,Word n){
        auto& a=registry::app;
        if(!own||servicing||!args||n!=3||Word(args[0])!=0xfa0954f4||
           !a.salePrice||error||!checked||!shown)return;
        if(Word(args[1])!=0x208b8757&&Word(args[1])!=0x04a5fc18)return;
        if(!stable()){perf.note("SaleV1 menu changed on review");return;}
        if(Word(args[1])==0x208b8757){
            confirm=warned=observed=false;
            if(matchedRead!=elapsed||!selected.matches(a.car)){
                perf.note("SaleV1 no matching registration on review");return;
            }
            if(offer.amount!=a.salePrice||!model||a.room<offer.amount||elapsed-a.checked>1){
                perf.note("SaleV1 funds or price changed on review");return;
            }
            salvage::counter.number(args[2],Word(offer.amount),data.price);
            confirm=salvage::counter.temporary==args[2]+56;
            perf.note(confirm?"SaleV1 native price replaced":"SaleV1 review amount unavailable");
        }else if(Word(args[1])==0x04a5fc18&&confirm){
            warned=matchedRead==elapsed&&named==elapsed&&candidate.matches(a.car);
            perf.note(warned?"SaleV1 matched vehicle warning":"SaleV1 warning changed");
        }
    }
    bool pay(const U* args,Word n,U* out){
        auto& a=registry::app;
        if(!args||n!=2||!out||!args[1]||servicing||!salesEnabled())return false;
        salvage::Sale sale{};
        if(!readTitle(args[1],&sale,sizeof sale)||sale.reason!=0x644afcbe||
           sale.kind!=0xb5a20449||sale.account!=0x545aa73a)return false;
        const Word owner=Word(args[0]);
        const bool target=own&&owner==selected.owner&&sale.guid==selected.id;
        if(!target||offer.condition==Damage::clean){
            if(a.sent&&a.car.inventory==owner&&a.car.row.guid==sale.guid){
                out[0]=UINT64_MAX;return true;
            }
            return false;
        }
        int32_t invalid=-1;
        readTitle(api->title_base+0xab3cd80,&invalid,4);
        out[0]=U(int64_t(invalid));
        auto refuse=[&](const char* reason){
            reset();show("Sale canceled.");show("%s",reason);return true;
        };
        U cls=0;
        if(error)return refuse(error);
        if(!shown||!confirm||!warned||!observed||!nativeReview||returning||!checked||
           !offer.amount||!stable()||!a.samePlayer()||!api->natives.on_script_thread()||
           sale.quantity!=1||sale.spec!=a.car.row.item||!stockdb::region(sale.type,24)||
           !readTitle(sale.type+16,&cls,8)||cls!=0xef1c886300b87cd0ULL||
           a.salePrice!=offer.amount||a.room<a.salePrice||elapsed-a.checked>1||
           !selected.matches(a.car)||health(a.car)!=offer.condition)
            return refuse("Review the vehicle and amount again.");
        servicing=true;
        auto& scan=a.scan;
        scan.startAll(a.original.owner,a.original.root);
        for(unsigned i=0;i<16&&scan.ongoing();i++)scan.advance(a.reader,a.original.owner,32);
        registry::Attachments parts{};
        bool ok=!scan.ongoing()&&a.original.consistent(scan.roster)&&!a.check(parts)&&
            a.parts.same(parts)&&stable()&&a.samePlayer();
        bool sent=ok&&a.remove(out);
        servicing=false;
        if(!ok)return refuse("Storage changed. Select the vehicle again.");
        if(!sent)return refuse("Removal unconfirmed. Check storage.");
        perf.note("SaleV1 stored sale submitted");
        reset();return true;
    }
    void tick(){
        auto& a=registry::app;
        bool back=shop::garage.cancelInput();
        if(nextMenu){
            U at=nextMenu;nextMenu=0;
            servicing=true;
            if(!begin(at))reset();
            servicing=false;
        }
        if(!own)return;
        if(!stable()){reset();return;}
        if(nativeReview){
            if(back)returning=true;
            if(!back&&returning){nativeReview=returning=confirm=observed=warned=false;}
            else {
                observed=confirm&&warned&&!returning;
                return;
            }
        }
        if(back){reset();return;}
        if(!checked){
            servicing=true;bool ok=ready();servicing=false;
            if(!ok){perf.note("SaleV1 registration or price not verified");reset();return;}
        }
        if(!checked||!model)return;
        if(a.salePrice&&!error&&a.checked>=0&&a.room<offer.amount)error="Insufficient space in BuckMe.";
        if(error){
            api->input_ext.block_key(api->input_ext.ctx,PENGVIN_VK_RETURN);
            api->input_ext.block_key(api->input_ext.ctx,PENGVIN_VK_SPACE);
        }
        draw(error!=nullptr);
    }
} shopPanel;
}
