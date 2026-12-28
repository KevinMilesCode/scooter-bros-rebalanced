#pragma once
// Only a stock, standard repair lookup can open this checkout. A fee
// of $1 in the shop database is a unit, not the damage bill.
namespace shop {
struct Garage {
    Car car{};
    uint32_t amount=0;
    // The paid yes/no dialog uses the lower part of the screen even
    // after Chapter 1. Its layout is independent of Joey's discount.
    bool joey=false,banner=false;
    uint32_t offerChapter=0;
    int paidReceipt=0;
    double checkReceipt=0;
    double standardUntil=0,freeUntil=0,paidUntil=0;
    double stationaryDeadline=0;
    Car offer{};
    int funds=-1,fromBank=0,fromCash=0;
    double until=0,guardUntil=0,reviewed=0,check=0,nextFunds=0;
    bool confirming=false,drain=false,usingPad=false,returning=false;
    enum Input { idle,keyboard,controller,ambiguous };
    Input queuedInput=idle;
    unsigned draws=0;
    bool released=false,queued=false,denied=false,stationary=false;
    struct Settlement {
        int before=0,price=0,bankStart=0,cashStart=0,bankPaid=0,cashPaid=0;
        double started=0,expires=0,firstClean=0,refundAt=0;
        bool ran=false,charged=false,normalized=false;
        unsigned dirty=0;
        Plate plate{};
    } pending{};
    static constexpr U debit=0x56495345424B4442ULL,credit=0x56495345424B4352ULL;
    static constexpr U stopped=0x8CECADBE873CCEE5ULL;
    bool open()const{return amount&&elapsed<until;}
    bool guards()const{return stationDisabled()&&elapsed>=freeUntil&&(pending.price||paidReceipt||denied||drain||elapsed<guardUntil);}
    // The free tutorial can also look up the ordinary unit price. Require
    // the separate paid confirmation before taking over in Chapter 1.
    void prompt(uint32_t key){
        if(!stationDisabled()||(key!=freeText&&key!=confirmText))return;
        if(key==freeText){
            if(!pending.price){paidReceipt=0;close();drain=false;guardUntil=0;}
            standardUntil=paidUntil=0;freeUntil=elapsed+4;
            perf.note("GarageV5 free repair left to story");return;
        }
        if(!state.supported()||elapsed<freeUntil)return;
        if(open()&&car.same(state.car)){banner=true;return;}
        if(guards())return;
        if(!offer.same(state.car))standardUntil=0;
        offer=state.car;paidUntil=elapsed+1;
        if(elapsed<standardUntil&&chapter::current()==chapter::first)observe();
    }
    void close(){
        standardUntil=paidUntil=0;
        returning=false;
        if(amount)guardUntil=std::min(guardUntil,elapsed+2);
        amount=0;queuedInput=idle;confirming=false;until=reviewed=check=0;if(!pending.price)nextFunds=0;released=queued=stationary=false;draws=0;funds=-1;
    }
    bool available()const{
        return !denied&&bank::bridge.load()&&session::handle&&api->natives.exists&&
            api->natives.exists(fixedId)&&api->natives.exists(stopped)&&
            api->input.block_title&&api->input_ext.block_key&&api->draw2d.text&&api->draw2d.rect&&api->memory_ext.output_size;
    }
    bool observe(){
        if(!stationDisabled()||focus.bound()||elapsed<freeUntil)return false;
        if(guards()||pending.price)return true;
        if(!state.supported()||!available()){
            if(state.car.owner&&!(state.signals&0x100)){
                state.signals|=0x100;
                perf.note("GarageV3 quote unavailable, check driver, condition and service support");
            }
            return false;
        }
        const auto currentChapter=chapter::current();
        if(!currentChapter||!freeRoam())return false;
        const bool first=currentChapter==chapter::first;
        if(first){
            if(!offer.same(state.car))paidUntil=0;
            offer=state.car;standardUntil=elapsed+1;
            if(elapsed>=paidUntil||!chapter::coastal(offer.car))return false;
            paidUntil=standardUntil=0;
        }
        auto q=pricing::atShop(pricing::Shop::garage,state.car.tier,state.car.value,INT32_MAX,first);
        if(q.result!=pricing::Result::quoted||q.cash<=0||q.cash>999999999)return false;
        banner=first||(elapsed<paidUntil&&offer.same(state.car));
        offerChapter=currentChapter;
        close();car=state.car;amount=uint32_t(q.cash);joey=first;
        pengvin_pad_t pad{};
        usingPad=api->input.pad_state&&api->input.pad_state(0,&pad);
        until=elapsed+30;guardUntil=until+2;stationaryDeadline=elapsed+5;
        char line[166];
        std::snprintf(line,sizeof line,"GarageV3 standard repair offer fee=598ef90a value=%d tier=%s quote=%u",
            car.value,name(car.tier),amount);
        perf.note(line);return true;
    }
    bool cancelInput()const{
        const auto& in=api->input;
        if(in.is_key_down&&(in.is_key_down(PENGVIN_VK_ESCAPE)||in.is_key_down(PENGVIN_VK_BACK)))return true;
        pengvin_pad_t pad{};
        return in.pad_state&&in.pad_state(0,&pad)&&(pad.buttons&(PENGVIN_PAD_B|PENGVIN_PAD_MENU|PENGVIN_PAD_VIEW));
    }
    static Input pressed(){
        const auto& in=api->input;
        const bool key=in.is_key_down&&in.is_key_down(PENGVIN_VK_RETURN);
        pengvin_pad_t pad{};
        const unsigned buttons=in.pad_state&&in.pad_state(0,&pad)?pad.buttons&PENGVIN_PAD_ALL_BUTTONS:0;
        if(buttons&&((buttons&PENGVIN_PAD_A)||key))return !key&&buttons==PENGVIN_PAD_A?controller:ambiguous;
        return key?keyboard:idle;
    }
    // PengVIn exposes the raw buttons to mods while suppressing the
    // title's copy for a single frame. Back stays with the original menu.
    static void capture(){
        api->input.block_title(api->input.ctx,PENGVIN_BLOCK_PAD_NAV|PENGVIN_BLOCK_MOUSE);
        // The underlying services can move to Sell or switch tabs even
        // while showing our confirmation. Reserve navigation until Back.
        for(auto key:{PENGVIN_VK_RETURN,PENGVIN_VK_SPACE,PENGVIN_VK_TAB,
            PENGVIN_VK_UP,PENGVIN_VK_DOWN,PENGVIN_VK_LEFT,PENGVIN_VK_RIGHT,
            PENGVIN_VK_W,PENGVIN_VK_A,PENGVIN_VK_S,PENGVIN_VK_D,PENGVIN_VK_Q,PENGVIN_VK_E})
            api->input_ext.block_key(api->input_ext.ctx,key);
    }
    bool current()const{
        Car now;
        if(!open()||focus.bound()||!stationDisabled()||!inspect(now)||!now.same(car)||
           now.tier!=car.tier||!get(stopped,now.car).yes())return false;
        const auto id=chapter::current();
        if(!id||id!=offerChapter||(joey&&!chapter::coastal(now.car))||elapsed<freeUntil)return false;
        auto q=pricing::atShop(pricing::Shop::garage,now.tier,now.value,INT32_MAX,joey);
        return q.result==pricing::Result::quoted&&q.cash==amount;
    }
    bool styled(unsigned w,unsigned h,repairPanel::Stage stage,unsigned due)const{
        const auto* m=catalog(car.model);
        unsigned device=usingPad&&api->input.pad_vendor?unsigned(api->input.pad_vendor(0)):0;
        if(usingPad&&!device)device=PENGVIN_PAD_VENDOR_XBOX;
        return repairPanel::panel.display({m?m->title:"Vehicle",name(car.tier),due,fromBank,fromCash,
            funds<0?0:std::max(0,int(due)-funds),stage,device,joey,
            banner||stage==repairPanel::Stage::pay||stage==repairPanel::Stage::processing},w,h);
    }
    void draw(uint32_t width,uint32_t height)const{
        using Stage=repairPanel::Stage;
        auto stage=!stationary?Stage::moving:queued?Stage::processing:funds<0?Stage::wait:
                   funds<int(amount)?Stage::shortfall:confirming?Stage::pay:Stage::review;
        if(styled(width,height,stage,amount))return;
        auto& d=api->draw2d;
        const float f=std::min(height/990.f,width/1360.f);
        const float x=0.f,y=height-336*f;
        auto rect=[&](float l,float t,float w,float h,uint32_t c){
            d.rect(d.ctx,x+l*f,y+t*f,w*f,h*f,c);
        };
        auto text=[&](const char* s,float l,float t,float scale,uint32_t c,int align=0){
            d.text(d.ctx,{reinterpret_cast<const uint8_t*>(s),std::strlen(s)},x+l*f,y+t*f,scale*f,c,align);
        };
        // Keep the fallback in the same corner even without textures.
        constexpr uint32_t white=0xffffffff,accent=0xc1ff64ff,soft=0xc5d6d2ff;
        d.rect(d.ctx,0,0,float(width),float(height),0x070a1096);
        // Joey's native Yes/No panel occupies the lower band and caches
        // the old price. Mask the whole panel while we own confirmation.
        if(banner||confirming)d.rect(d.ctx,0,height*.72f,float(width),height*.28f,0x0e131aff);
        else d.rect(d.ctx,0,height*.92f,float(width),height*.08f,0x0e131aff);
        rect(0,0,560,336,0x0e1917ff);
        rect(0,0,560,4,accent);
        const auto* m=catalog(car.model);
        text(confirming?"GARAGE   /   CONFIRM PAYMENT":"GARAGE   /   REPAIR",26,21,1.04f,accent);
        text(m?m->title:"Vehicle",26,57,m&&std::strlen(m->title)>29?1.06f:1.39f,white);
        char line[96];std::snprintf(line,sizeof line,"%s damage",name(car.tier));
        if(line[0]>='a'&&line[0]<='z')line[0]-='a'-'A';
        text(line,26,96,1.07f,soft);
        rect(0,134,560,75,0x20342eff);
        text(joey?"Joey  /  Chapter 1   -50%":"Repair total",26,158,joey?1.05f:1.19f,white);
        invoice::Dollars price(amount);
        text(price.s,534,147,1.96f,accent,2);
        const bool canPay=stationary&&!queued&&funds>=int(amount);
        if(canPay){
            if(fromBank&&fromCash)std::snprintf(line,sizeof line,"BuckMe %s  +  Cash %s",
                invoice::Dollars(fromBank).s,invoice::Dollars(fromCash).s);
            else std::snprintf(line,sizeof line,"%s  %s",fromBank?"BuckMe":"Pocket cash",price.s);
        }else if(funds>=0&&stationary&&!queued)
            std::snprintf(line,sizeof line,"%s available  /  %s short",invoice::Dollars(funds).s,invoice::Dollars(amount-funds).s);
        else std::snprintf(line,sizeof line,"%s",!stationary?"Stop in the driver seat to confirm":
                           queued?"Processing payment":joey?"Checking pocket cash":"Checking available funds");
        text(line,26,226,1.05f,white);
        rect(26,268,508,1,0x465953ff);
        const bool pad=usingPad;
        if(canPay)text(confirming?(pad?"A / Cross   Pay":"Enter   Pay"):(pad?"A / Cross   Review":"Enter   Review"),26,288,1.12f,accent);
        if(!queued)text(pad?"B / Circle   Cancel":"Esc   Cancel",534,288,1.06f,soft,2);
    }
    // The title leaves its original paid Yes/No panel open after a custom
    // repair. Keep its Yes button covered and blocked. Only Back goes through.
    void receiptPanel(){
        if(cancelInput()&&!pending.price){paidReceipt=0;guardUntil=elapsed+2;return;}
        if(paidReceipt&&elapsed>=checkReceipt){
            checkReceipt=elapsed+.25;
            Car now;
            if(!inspect(now)||!now.same(car)||!get(stopped,car.car).yes()||
               chapter::current()!=offerChapter||(joey&&!chapter::coastal(car.car))){
                paidReceipt=0;return;
            }
        }
        capture();
        uint32_t w=0,h=0;
        api->memory_ext.output_size(api->memory_ext.ctx,&w,&h);
        if(w<640||h<360)return;
        if(styled(w,h,pending.price?repairPanel::Stage::processing:repairPanel::Stage::receipt,
                  unsigned(pending.price?pending.price:paidReceipt)))return;
        auto& d=api->draw2d;
        const float scale=std::min(h/990.f,w/1360.f);
        d.rect(d.ctx,0,h*.72f,float(w),h*.28f,0x0e1917ff);
        d.rect(d.ctx,0,h*.72f,float(w),3*scale,0xc1ff64ff);
        char line[100];
        if(pending.price)std::snprintf(line,sizeof line,"Processing repair");
        else std::snprintf(line,sizeof line,"Repaired   /   %s paid with %s",invoice::Dollars(paidReceipt).s,
                           fromBank?(fromCash?"BuckMe and cash":"BuckMe"):"cash");
        d.text(d.ctx,{reinterpret_cast<const uint8_t*>(line),std::strlen(line)},44*scale,h*.80f,1.5f*scale,0xffffffff,0);
        if(!pending.price){
            const char* back=usingPad?"B / Circle   Leave garage":"Esc   Leave garage";
            d.text(d.ctx,{reinterpret_cast<const uint8_t*>(back),std::strlen(back)},44*scale,h*.9f,1.15f*scale,0xc1ff64ff,0);
        }
    }
    void tick(double){
        const bool focused=!api->input.window_focused||api->input.window_focused();
        if(banner&&(paidReceipt||pending.price)){receiptPanel();return;}
        if(drain){
            if(pressed()==idle||cancelInput()||elapsed>=guardUntil)drain=false;
            else capture();
        }
        if(!amount)return;
        // Keep the stock checkout blocked while the stopped driver is
        // reading either type of quote. current() rechecks the driver,
        // chapter and price before accepting any input.
        if(stationary&&open()&&until<elapsed+15){until=elapsed+30;guardUntil=until+2;}
        if(!focused&&open()){
            queued=confirming=released=false;queuedInput=idle;capture();return;
        }
        if(!focused){close();return;}
        // From payment review at a list shop, one Back returns to the
        // quoted amount. A held Back must not also exit the services list.
        const bool back=cancelInput();
        returning=!banner&&back&&(returning||confirming)&&!queued;
        if(!open()||focus.bound()||(back&&!returning)||!available()||!stationDisabled()){
            close();return;
        }
        if(returning){
            confirming=released=false;
            api->input_ext.block_key(api->input_ext.ctx,PENGVIN_VK_ESCAPE);
            api->input_ext.block_key(api->input_ext.ctx,PENGVIN_VK_BACK);
        }
        if(elapsed>=check){
            check=elapsed+.15;
            const bool wasStopped=stationary;
            stationary=current();
            if(banner&&stationary)stationaryDeadline=elapsed+1;
            if(!stationary&&((!banner&&wasStopped)||elapsed>stationaryDeadline)){
                perf.note("GarageV3 quote canceled, no stationary matching driver");
                close();return;
            }
        }
        uint32_t w=0,h=0;
        api->memory_ext.output_size(api->memory_ext.ctx,&w,&h);
        if(w<640||h<360||w>16384||h>16384){close();return;}
        const auto input=pressed();
        if(input==controller||input==keyboard)usingPad=input==controller;
        capture();
        draw(w,h);
        if(++draws==1)perf.note(banner?"GarageV6 full-width quote drawn":"GarageV7 lower-left quote drawn");
        if(returning||!stationary||funds<int(amount)||input==ambiguous){
            released=confirming=queued=false;return;
        }
        if(queued)return;
        if(input==idle){released=true;return;}
        if(!released)return;
        released=false;
        if(draws<2)return;
        if(!confirming){
            confirming=true;reviewed=elapsed;
            perf.note("GarageV3 review opened");return;
        }
        if(elapsed-reviewed<.35)return;
        queued=true;queuedInput=input;
    }
    int book(U operation,uint32_t price){
        auto h=bank::bridge.load();
        if(!bank::inDispatch||!h||!price||session::stale())return -1;
        vise_native_ctx_v1 c{};
        c.size=sizeof c;c.arg_count=1;c.args[0]=price;
        return h->invoke_native(h->ctx,operation,&c)==VISE_OK&&c.return_count==1&&c.returns[0]<=999999999?
            int(c.returns[0]):-1;
    }
    void unresolved(const char* reason){
        pending={};denied=true;
        perf.note(reason);
        show("Repair payment unconfirmed.");
        show("Check your balances before retrying.");
    }
    void finish(bool repaired,int actual){
        const int price=pending.price;
        char line[176];
        std::snprintf(line,sizeof line,"GarageV3 quote=%d booked=%d fixed=%d refund=%d observed_change=%d elapsed_ms=%d",
            price,price,int(repaired),repaired?0:price,pending.before-actual,int(1000*(elapsed-pending.started)));
        auto source=pending.cashPaid?(pending.bankPaid?"BuckMe and cash":"pocket cash"):"BuckMe";
        perf.note(line);pending={};denied=false;guardUntil=elapsed+2;
        if(repaired){
            if(banner){paidReceipt=price;checkReceipt=elapsed+.25;drain=false;}
            else show("Repaired | %s from %s",invoice::Dollars(price).s,source);
        }
        else {
            show("Repair failed.");
            show("%s returned to %s.",invoice::Dollars(price).s,source);
        }
    }
    void receipt(){
        auto& t=pending;
        if(!t.price||elapsed<nextFunds)return;
        nextFunds=elapsed+.15;
        if(session::stale()||fleet::Reader{}.current()!=car.owner||elapsed>=t.expires){
            unresolved("GarageV3 settlement unconfirmed");return;
        }
        const int account=t.bankPaid?bank::balance():0,cash=t.cashPaid?bank::wallet():0;
        if(account<0||cash<0)return;
        const int actual=account+cash;
        const bool debited=account==t.bankStart-t.bankPaid&&cash==t.cashStart-t.cashPaid;
        const bool original=account==t.bankStart&&cash==t.cashStart;
        const bool inFlight=account==t.bankStart&&cash==t.cashStart-t.cashPaid;
        if(t.refundAt){
            if(original)finish(false,actual);
            else if((account!=t.bankStart&&account!=t.bankStart-t.bankPaid)||
                    (cash!=t.cashStart&&cash!=t.cashStart-t.cashPaid))unresolved("GarageV3 unexpected refund balance, no retry");
            return;
        }
        if(!debited&&inFlight&&!t.charged)return;
        if(!debited){
            unresolved("GarageV3 unexpected debit balance, no retry");return;
        }
        if(!t.charged){perf.note("GarageV3 debit observed");t.charged=true;}
        // The title can publish the repair on a later tick. Never infer
        // failure from an incomplete first read, a different car or a
        // transient loss of the driver during the shop transition.
        Car now{};
        if(!inspect(now)||!now.same(car)||session::stale()){
            t.firstClean=0;t.dirty=0;return;
        }
        const double age=elapsed-t.started;
        if(now.tier==Damage::clean){
            if(!t.firstClean){t.firstClean=elapsed;return;}
            if(elapsed-t.firstClean<.15)return;
            Plate::sample(now.car).report("garage-after",t.plate);
            recent.update(now);previous=now;state.update(now);
            finish(true,actual);return;
        }
        t.firstClean=0;
        if(!get(stopped,now.car).yes()){t.dirty=0;return;}
        ++t.dirty;
        // Complete a partial repair once, only on the verified stopped
        // vehicle. Do not repeat FIXED or charge a second time.
        if(t.ran&&!t.normalized&&age>=1.0&&t.dirty>=2){
            t.normalized=true;
            const auto v=now.car;
            constexpr U full=0x3f800000u;
            if(now.engine<.999f)invoke(0x74B9AB107423A466,{v.a,v.b,full});
            if(now.body<.999f)invoke(0x0D73985FAA33551B,{v.a,v.b,full});
            if(now.tank<.999f)invoke(0x1C4136B3954D6E71,{v.a,v.b,full});
            return;
        }
        if(age<3.5||t.dirty<4||session::stale())return;
        Plate::sample(now.car).report("garage-failed",t.plate);
        t.refundAt=elapsed;t.expires=elapsed+6;
        const bool cashBack=!t.cashPaid||bank::wallet(t.cashPaid)==t.cashStart;
        const bool bankBack=!t.bankPaid||book(credit,uint32_t(t.bankPaid))==t.bankPaid;
        if(!cashBack||!bankBack){
            unresolved("GarageV3 credit unconfirmed, no retry");return;
        }
        perf.note("GarageV3 refund requested, waiting for balance");
    }
    void settle(){
        if(pending.price){receipt();return;}
        if(!open()||!draws)return;
        if(!queued&&elapsed<nextFunds)return;
        nextFunds=elapsed+.25;
        const int account=joey?0:bank::balance();
        const int cash=account>=0&&account<int(amount)?bank::wallet():0;
        funds=account<0||cash<0?-1:account+cash;
        const int bankPart=std::max(0,std::min(account,int(amount)));
        const int cashPart=int(amount)-bankPart;
        if(confirming&&(fromBank!=bankPart||fromCash!=cashPart||funds<int(amount))){
            queued=confirming=released=false;queuedInput=idle;
            perf.note("GarageV5 payment changed, review required");
        }
        fromBank=bankPart;fromCash=cashPart;
        if(!queued)return;
        if(queuedInput==idle||pressed()!=queuedInput||cancelInput()||!current()||!available()||
           (api->input.window_focused&&!api->input.window_focused())||funds<int(amount)){
            close();show("Garage repair canceled. No payment taken.");return;
        }
        // Consume the confirmation before invoking either service. Do
        // not use a second payment path if the first result is unknown.
        const auto price=amount;
        const auto v=car.car;
        const int bankStart=fromBank?account:0,cashStart=fromCash?cash:0;
        close();drain=denied=true;guardUntil=elapsed+2;
        const auto plate=Plate::sample(v);
        plate.report("garage-before",{});
        // Cash is synchronous. Only submit the bank remainder once the
        // exact cash debit has been observed. Roll back a refused split.
        if(fromCash&&(session::stale()||bank::wallet(-fromCash)!=cashStart-fromCash)){
            unresolved("GarageV5 cash debit unconfirmed");return;
        }
        const int took=fromBank?book(debit,fromBank):0;
        if(took!=fromBank){
            if(fromCash&&(session::stale()||bank::wallet()!=cashStart-fromCash||
               bank::wallet(fromCash)!=cashStart)){unresolved("GarageV5 split rollback unconfirmed");return;}
            if(!took)denied=false;
            perf.note(took?"GarageV3 debit unconfirmed":"GarageV3 debit refused");
            show(took?"Payment unconfirmed. Check BuckMe.":"Payment declined. No repair made.");
            return;
        }
        pending.before=bankStart+cashStart;pending.price=int(price);pending.plate=plate;
        pending.bankStart=bankStart;pending.cashStart=cashStart;
        pending.bankPaid=fromBank;pending.cashPaid=fromCash;
        pending.started=elapsed;pending.expires=elapsed+8;
        pending.ran=!session::stale()&&invoke(fixedId,{v.a,v.b}).ok;
        nextFunds=elapsed+.15;
        perf.note(pending.ran?"GarageV3 repair requested, waiting for result":"GarageV3 repair call refused");
    }
} garage;
}
