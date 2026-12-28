#pragma once
struct PhoneRate {
    scooter::Identity id{};
    fleet::Lookup ownership{};
    scooter::Request request{};
    int stock=0;
    bool estimated=false;
    double retry=0;
    bool matches(scooter::Identity x)const{
        return x.valid()&&x.model==id.model&&x.serial==id.serial&&x.variant==id.variant&&x.saveKey==id.saveKey;
    }
    void update(scooter::Identity selected,bool trace){
        if(!matches(selected)){
            *this={};id=selected;
            if(id.valid()&&catalog(id.model)){
                ownership.start(id);
                // Read once per selection. A part's raw magnitude is not a
                // fraction of health and cannot authorize a price change.
                if(trace){
                    stored::Snapshot snap;
                    bool found=stored::lookup(api->title_base,id,readTitle,snap);
                    char note[180];
                    std::snprintf(note,sizeof note,
                        "StoredPartsV1 record=%u match=%u spec=%08x preset=%08x count=%u shell_raw=%.6g",
                        id.serial,found?unsigned(snap.match):0u,snap.spec,snap.preset,snap.count,
                        snap.shell()?double(*snap.shell()):-1.);
                    perf.note(note);
                }
            }
        }
        if(!id.valid()||!catalog(id.model))return;
        ownership.poll(trace);
        auto native=scooter::readRequest(focus);
        auto current=checkout.review(native);
        if(trace&&current.known()&&!request.same(current)){
            char s[190];
            std::snprintf(s,sizeof s,"RequestV1 record=%u layout_hint=%s base=%u distance_charge=%u repair_input=%u dollar_equivalent=%d native_match=%d",
                id.serial,current.layout==scooter::Presentation::credits?"credits":"dollars",
                current.base,current.distanceCharge,current.repair,current.original(),int(native.same(current)));
            perf.note(s);
        }
        request=current;
        if(elapsed<retry)return;
        retry=elapsed+4;
        const auto* entry=catalog(id.model);
        if(!entry)return;
        int next=stockdb::listPrice(api->title_base,entry->spec,readTitle,entry->estimate,&estimated);
        if(trace&&(next!=stock||!stock)){
            char s[180];
            std::snprintf(s,sizeof s,"RateV2 record=%u spec=%08x list_price=%d estimated=%d",id.serial,entry->spec,next,int(estimated));
            perf.note(s);
        }
        stock=next;
    }
} rate;
