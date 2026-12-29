#pragma once
// Intervene on vehicle selection, before the script constructs Request.
// The game alone creates orders, charges money and repairs the car.
struct Checkout {
    using Page=scooter::Focus::Checkout;
    scooter::Identity id{};
    uintptr_t address=0;
    uint32_t original=0,price=0;
    uint32_t labor=0;
    bool switched=false,observed=false,confirmed=false,failed=false;
    double selected=0,confirmUntil=0;
    unsigned outcome=0,refreshes=0;
    uint32_t distance=0,driver=0,section=0;
    Damage tier=Damage::unknown;
    bool ready=false,impounded=false;
    fleet::Search::Ticket ticket{};
    fleet::Guid registration{};
    delivery::Evidence snapshot{};
    bool canChoose=false,only=false;
    uint32_t fare()const{return only?0:price;}
    void controls(){
        if(!canChoose||switched||!observed||failed||confirmed||!focus.onService()||
           !handset.painted||handset.previous.state==invoice::picker||!handset.focused)return;
        const auto& input=api->input;
        if(input.window_focused&&!input.window_focused())return;
        pengvin_pad_t pad{};
        if(input.pad_state&&!input.pad_state(0,&pad))pad={};
        bool left=(pad.buttons&PENGVIN_PAD_DPAD_LEFT)||(input.is_key_down&&input.is_key_down(PENGVIN_VK_LEFT));
        bool right=(pad.buttons&PENGVIN_PAD_DPAD_RIGHT)||(input.is_key_down&&input.is_key_down(PENGVIN_VK_RIGHT));
        if(left!=right&&left!=only){only=left;ready=false;remaining=0;}
    }
    int availableCash=-1;
    double balanceAt=0;
    void refreshCash(){
        if(!address||confirmed||failed||!observed||switched||elapsed<balanceAt)return;
        balanceAt=elapsed+.25;
        availableCash=bank::balance();
    }
    bool shortOfCash(uint32_t amount)const{
        return availableCash>=0&&uint32_t(availableCash)<amount;
    }
    bool blockedPremium=false;
    bool matches(const Page& p)const{
        return p.address==address&&id.model==p.id.model&&id.serial==p.id.serial&&
           id.variant==p.id.variant&&id.saveKey==p.id.saveKey;
    }
    bool read(Page& p)const{
        if(!api->memory.write||session::stale()||!focus.checkout(readTitle,p))return false;
        return matches(p);
    }
    static bool set(uintptr_t dst,uint32_t old,uint32_t value){
        uint32_t v{};
        if(!readTitle(dst,&v,4)||v!=old||session::stale())return false;
        if(!api->memory.write(dst,reinterpret_cast<const uint8_t*>(&value),4))return false;
        return readTitle(dst,&v,4)&&v==value;
    }
    void restore(){
        handset.hide();
        Page p;
        if(address&&read(p)){
            if(price!=original&&!confirmed)for(unsigned off:{0xfcu,0x120u,0x150u}){
                if(p.at(off)==price&&(off!=0x150u||p.service()))set(address+off,price,original);
            }
            if(switched&&p.at(0x144)==0&&p.at(0x14c)==1){
                if(set(address+0x14c,1,0))set(address+0x144,0,1);
            }
        }
        *this={};
    }
    void begin(){
        if(address||!handset.handle)return;
        Page p;
        if(!api->memory.write||!focus.checkout(readTitle,p)||p.service()||!p.available()||!p.consistent()||session::stale())return;
        const auto* model=catalog(p.id.model);
        if(!model)return;
        id=p.id;address=p.address;original=price=p.at(0x120);distance=p.at(0x128);selected=elapsed;
        section=p.at(0x114);
        if(!original){tier=Damage::clean;return;}
        if(original>100000)return;
        // A measured recent tier takes priority. The parked car's $ amount
        // is not a list price. No estimate of severe damage from it alone.
        const Car* hit=recent.find(id);
        if(!hit||hit->tier==Damage::clean||hit->tier==Damage::unknown||hit->value<=0){outcome=5;return;}
        const auto& driven=*hit;driver=driven.owner;tier=driven.tier;
        int stock=stockdb::listPrice(api->title_base,model->spec,readTitle,model->estimate);
        if(stock!=driven.value)return;
        auto q=pricing::preview(pricing::Location::available,driven.tier,stock,INT32_MAX,pricing::Member::standard,0);
        if(q.result!=pricing::Result::quoted||q.cash<=0||q.cash>100000000)return;
        labor=uint32_t(q.repair);price=uint32_t(q.cash);
        canChoose=delivery::eligible(driven)&&snapshot.capture(id);
        only=canChoose;
        char info[136];
        std::snprintf(info,sizeof info,"DeliveryV1 record=%u option=%d parts=%u mask=%02x",id.serial,
            int(canChoose),snapshot.parts.count,unsigned(snapshot.parts.flags&255));
        perf.note(info);
        if(price==original){outcome=1;return;}
        if(!set(address+0xfc,original,price)||!set(address+0x120,original,price)){
            failed=true;
            restore();
            outcome=4;
        }else outcome=1;
    }
    // The game refreshes +120 and +150 continuously, including a frame
    // where only +120 has been refreshed. Keep the displayed bill separate
    // from these transient inputs. No repeated per-frame writes.
    bool recognized(const Page& p)const{
        return p.service()&&p.available()&&p.at(0x114)==section&&p.at(0x128)==distance&&
            ((p.consistent()&&p.at(0x120)==price)||
             (price!=original&&p.at(0x120)==original&&
              ((p.at(0xfc)==price&&(p.at(0x150)==price||p.at(0x150)==original))||
               (p.at(0xfc)==original&&p.at(0x150)==original))));
    }
    bool stage(Page& p,bool dispatch=false){
        if(!recognized(p)||failed||confirmed!=dispatch)return false;
        if(p.consistent()&&p.at(0x150)==price)return true;
        for(unsigned off:{0xfcu,0x120u,0x150u}){
            if(p.at(off)==original&&!set(address+off,original,price))return false;
        }
        if(!read(p)||!p.service()||!p.available()||!p.consistent()||
            p.at(0x150)!=price||p.at(0x128)!=distance)return false;
        ++refreshes;outcome=7;return true;
    }
    // The native vehicle summon fee flag followed the only observed
    // paid Request. Check a late rebuild only at that one boundary.
    void dispatchCheck(){
        if(!confirmed||(!price&&!only)||switched||failed||elapsed>confirmUntil||!useApp())return;
        confirmUntil=-1;
        Page p;
        if(!read(p)||!p.service()||p.at(0x144)||p.at(0x14c)!=1||!recognized(p))return;
        outcome=stage(p,true)?8:9;
    }
    void transition(){
        if(!address||failed||observed||confirmed||!useApp())return;
        Page p;
        if(!read(p)||!recognized(p))return;
        if(!stage(p)){failed=true;outcome=4;return;}
        if(p.at(0x144)==1&&!p.at(0x14c)){
            canChoose=only=false;
            // The paired saves differed here on entering service. Do not
            // alter entitlement, the fee table or the remaining daily uses.
            if(!set(address+0x144,1,0))return;
            if(!set(address+0x14c,0,1)){
                set(address+0x144,0,1);failed=true;outcome=4;return;
            }
            switched=true;
            if(!read(p)){failed=true;outcome=4;return;}
        }
        if(p.at(0x144)||p.at(0x14c)!=1)return;
        // Some saves first publish the detailed record as the service
        // page is created. Never change service after the player sees it.
        if(!switched&&!canChoose&&price!=original&&!snapshot.parts.count){
            const auto* hit=recent.find(id);
            if(hit&&delivery::eligible(*hit)&&snapshot.capture(id))canChoose=only=true;
        }
        distance=p.at(0x128);
        observed=p.consistent()&&p.at(0x150)==price;
        if(refreshes)outcome=7;
        else if(switched)outcome=2;
        else if(observed&&original!=price)outcome=3;
    }
    // A quote is not a receipt. Only the confirmation path below can
    // submit a verified order. The quote remains visible during rebuilds.
    scooter::Request review(const scooter::Request& native)const{
        if(!address||confirmed||!observed||failed||!price||price==original)return native;
        Page p;
        if(!read(p)||!recognized(p)||p.at(0x144)||p.at(0x14c)!=1)return {};
        return {id,p.at(0x15c),distance,fare(),scooter::Presentation::dollars};
    }
    bool present(const scooter::Request& r,bool measured)const{
        if(confirmed){
            if(!handset.painted||handset.serial!=id.serial)return false;
            auto bill=handset.previous;bill.state=invoice::sending;
            return handset.display(id.serial,bill);
        }
        if(impounded)return handset.display(id.serial,{catalog(id.model)->title,"Collect this car at the impound lot.",0,0,0,0,invoice::invalid,false});
        if(original&&!labor)return false;
        bool verified=observed&&!failed&&r.known()&&r.vehicle.serial==id.serial&&
            r.repair==fare()&&r.distanceCharge==distance&&r.layout==scooter::Presentation::dollars;
        const auto* model=catalog(id.model);
        if(!model)return false;
        const char* desc="No repairs needed";
        switch(tier){
            case Damage::cosmetic:desc="Minor damage";break;
            case Damage::moderate:desc="Moderate damage";break;
            case Damage::severe:desc="Severe damage";break;
            case Damage::disabled:desc="Disabled vehicle";break;
            case Damage::totaled:desc="Total rebuild";break;
            default:break;
        }
        const bool accept=verified&&ready&&(!price||measured);
        auto state=switched?invoice::preview:failed||(observed&&!verified)?invoice::invalid:
            delivery::job.active()&&delivery::job.asIs?invoice::invalid:
            accept&&shortOfCash(100+distance+fare())?invoice::funds:
            accept?invoice::available:
            elapsed-selected<3?invoice::checking:invoice::invalid;
        invoice::Bill bill{model->title,desc,100,distance,labor,price-labor,state,handset.focused,0,0,canChoose&&!switched,only&&!switched};
        if(state==invoice::invalid)bill.condition=delivery::job.active()&&delivery::job.asIs?
            "Another delivery is in progress.":"Reopen the vehicle to check its price.";
        if(garageList::list.duplicates(id.model)){
            bill.vehicleId=id.serial;
            if(!accept){
                if(state==invoice::funds||state==invoice::preview)
                    bill.state=elapsed-selected<3?invoice::checking:invoice::invalid;
                bill.condition="Could not verify this registration.";
                bill.base=bill.distance=bill.repair=bill.markup=0;
            }
        }
        return handset.display(id.serial,bill);
    }
    // Stage a zero repair line only at the final native Request. Review
    // and Back always retain the original and full-quote amounts.
    bool submit(Page& p,const Car* hit){
        fleet::Reader inventory;
        if(!ready||!ticket.current(inventory,id)||session::stale()){
            perf.note("CheckoutV2 registration or location changed");return false;
        }
        if(only&&(!canChoose||!hit||!delivery::eligible(*hit)||
                  !snapshot.current(id)))return false;
        Car source{};
        if(price){
            if(!hit||!registration.valid()||!hit->link.matches(driver,registration.words))return false;
            // A parked source may have streamed out. A handle still in
            // the world must continue to name this exact registered car.
            // Delivery only does this check in Handoff::save.
            if(!only){
                auto exists=get(0xD1F0E9882BD42914,hit->car);
                if(!exists.ok||(exists.yes()&&(!inspect(source,&id,hit->car)||source.owner!=driver||
                   source.tier!=tier||!source.link.matches(driver,registration.words)))||session::stale()){
                    perf.note("CheckoutV2 repair source changed");return false;
                }
            }
        }
        if((delivery::job.active()&&delivery::job.asIs)||!stage(p)||!p.consistent()||p.at(0x128)!=distance||p.at(0x150)!=price||
           p.at(0x144)||p.at(0x14c)!=1||!p.available())return false;
        if(!delivery::job.asIs||!delivery::job.active())delivery::reset();
        if(only){
            const unsigned offsets[]={0xfc,0x120,0x150};
            unsigned done=0;
            while(done<3&&set(address+offsets[done],price,0))++done;
            if(done<3||!read(p)||!p.consistent()||!p.service()||!p.available()||p.at(0x150)||
               p.at(0x128)!=distance||p.at(0x144)||p.at(0x14c)!=1){
                if(read(p)&&p.service())while(done)set(address+offsets[--done],0,price);
                return false;
            }
            delivery::job={id,snapshot,driver,elapsed+45,true};
            if(!delivery::handoff.save(*hit,registration,availableCash,p.at(0x15c)+distance)){
                perf.note("HandoffV1 copy unavailable, request canceled");
                show("Delivery canceled. Damage unverified.");
                delivery::reset();
                if(read(p)&&p.service())while(done)set(address+offsets[--done],0,price);
                return false;
            }
            price=0;
        }else if(price){
            delivery::job={id,snapshot,driver,elapsed+45,false};
            if(source.car.valid())delivery::handoff.watchRepair(source,registration,availableCash,p.at(0x15c)+distance+price);
        }
        return true;
    }
    void sample(){
        transition();
        if(!outcome)return;
        if(outcome==6)show(blockedPremium?
            "Premium unavailable. No order sent.":
            "Repair price unverified. No order sent.");
        char line[164];
        std::snprintf(line,sizeof line,"CheckoutV1 stage=%u repair_before=%u repair_after=%u dollar_attempt=%d accepted_fields=%d refreshes=%u",
            outcome,original,price,int(switched),int(observed),refreshes);
        perf.note(line);outcome=0;
    }
    // The title handles the normal Back event. Never turn a failed or
    // unverified quote into a new order. No fabricated confirmation.
    bool event(uintptr_t packet,uint32_t key,uint32_t row){
        if(key==0x2550b557&&focus.listPage()){
            handset.enterService(focus.identity());
            begin();return false;
        }
        if(handset.renaming&&!focus.servicePage())return false;
        if(focus.servicePage()&&key!=0x728e4b44&&key!=0xde4d21cb&&key!=0x07d79629&&
           (key==0xaf0b18d6||row==1)){
            Page page;
            const bool tool=key==0xaf0b18d6&&(row==2||row==3)&&
                handset.painted&&handset.previous.actions&&handset.previous.actionRow==row&&
                handset.serviceRow==row&&focus.checkout(readTitle,page)&&page.service()&&
                page.id.serial==handset.serial&&handset.sameVehicle(page.id)&&(!address||matches(page))&&
                !page.at(0x144)&&page.at(0x14c)==1&&!switched&&!confirmed&&!session::stale();
            if(tool){
                if(row==3){handset.renaming=page.id.serial;handset.namePageSeen=false;}
                return false; // Let the native waypoint and name picker run.
            }
            const uint32_t back[]={3,0x728e4b44};
            if(!api->memory.write||!api->memory.write(packet+4,reinterpret_cast<const uint8_t*>(back),sizeof back))return false;
            if(address)restore();
            return true;
        }
        if(!address&&focus.servicePage()&&key==0x07d79629){
            // The stock event may arrive after a failed render or before
            // the invalid page paints. Reject a known unquoted service.
            Page raw;
            if(!handset.painted&&(!handset.handle||!focus.checkout(readTitle,raw)||!raw.service()))return false;
            const uint32_t back[]={3,0x728e4b44};
            return api->memory.write&&api->memory.write(packet+4,reinterpret_cast<const uint8_t*>(back),sizeof back);
        }
        if(!address)return false;
        if(key==0x728e4b44||key==0xde4d21cb){restore();return false;}

        Page p;
        const bool service=read(p)&&p.service();
        // If the selection changed since the last tick, cancel only the
        // pending Request. Never restore into a replacement app or vehicle.
        if(!service&&(key!=0x07d79629||!focus.onService()))return false;
        const Car* hit=recent.find(id);
        if(service&&p.available()&&ready&&(!price||(hit&&hit->owner==driver&&hit->tier==tier))&&
           !shortOfCash(p.at(0x15c)+distance+fare())&&
           handset.offers(id.serial,p.at(0x15c)+distance+fare())&&handset.previous.only==only&&
           !switched&&!failed&&!confirmed&&observed&&key==0x07d79629&&
           !p.at(0x144)&&p.at(0x14c)==1&&recognized(p)&&submit(p,hit)){
            confirmed=true;confirmUntil=elapsed+1;outcome=10;if(price||only)recent={};return false;
        }
        const uint32_t back[]={3,0x728e4b44};
        bool blocked=api->memory.write(packet+4,reinterpret_cast<const uint8_t*>(back),sizeof back);
        if(blocked){bool wasPremium=switched;restore();outcome=6;blockedPremium=wasPremium;}
        return blocked;
    }
} checkout;
