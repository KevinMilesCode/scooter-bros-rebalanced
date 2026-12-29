#pragma once
// Only observe BuckMe while reviewing a native request and for at most
// 45 s after its Select event. Account changes do not prove delivery.
struct Receipt {
    scooter::Request baseline{};
    int balance=-1;
    uint32_t owner=0;
    double next=0,expires=0,measured=0;
    bool pending=false;
    void select(uint32_t serial,uint32_t actionId){
        if(pending||balance<0||!owner||!baseline.same(rate.request)||
           serial!=baseline.vehicle.serial||elapsed-measured>1.0||actionId!=0x07d79629)return;
        pending=true;expires=elapsed+45;
    }
    void observe(){
        if(!pending&&!rate.request.known()){*this={};return;}
        if(pending&&elapsed>=expires){
            perf.note("ReceiptV1 window_ended no_observed_change");*this={};return;
        }
        if(elapsed<next&&(!events.pending||pending))return;
        if(events.pending&&events.parameter==0x07d79629&&!pending)return;
        auto id=rate.ownership.reader.current();
        if(!id||(owner&&id!=owner)){*this={};return;}
        const int actual=bank::balance();
        if(actual<0){*this={};return;}
        if(pending&&actual!=balance){
            char line[186];
            std::snprintf(line,sizeof line,"ReceiptV1 record=%u quoted_equivalent=%d observed_decrease=%d elapsed_ms=%d",
                baseline.vehicle.serial,baseline.original(),balance-actual,int((elapsed-expires+45)*1000));
            perf.note(line);*this={};return;
        }
        if(!pending){
            owner=id;baseline=rate.request;balance=actual;measured=elapsed;
        }
        next=elapsed+.25;
    }
} receipt;
