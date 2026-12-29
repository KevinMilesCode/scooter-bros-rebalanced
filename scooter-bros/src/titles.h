#pragma once
#include "dealer_loyalty.h"
// Each story save carries its own small set of paid orders. The host keeps
// these out of the game's data. Never infer a sale from a model or a bay.
namespace titles {
using Word=uint32_t;
constexpr unsigned maximum=96;
struct Record {
    Word guid[4]{},item=0,serial=0,key=0,paid=0;
    bool valid() const {
        return guid[0]==0x80000000u&&(guid[2]||guid[3])&&item&&item!=UINT32_MAX&&
            serial&&serial!=UINT32_MAX&&key&&key!=UINT32_MAX&&paid&&paid<=100000000;
    }
    bool same(const Record& b) const {
        return serial==b.serial&&item==b.item&&key==b.key&&!std::memcmp(guid,b.guid,16);
    }
    bool conflicts(const Record& b)const {
        return serial==b.serial||key==b.key||!std::memcmp(guid,b.guid,16);
    }
};
struct Ledger {
    Word magic=0x32544353,version=2,count=0,reserved=0;
    Record entries[maximum]{};
    carma::History history{};
    bool decode(int64_t size){
        if(size==int64_t(sizeof(*this)-sizeof(history))&&version==1&&count<=maximum){
            history={};
            for(unsigned i=0;i<count;++i)history.purchased(entries[i].paid);
            version=2;
        }else if(size!=int64_t(sizeof(*this))||version!=2)return false;
        return valid();
    }
    bool valid()const{
        if(magic!=0x32544353||version!=2||count>maximum||reserved||history.spend>INT64_MAX)return false;
        uint64_t current=0;
        for(unsigned i=0;i<count;++i){
            if(!entries[i].valid())return false;
            current+=entries[i].paid;
            if(current>history.spend)return false;
            for(unsigned j=0;j<i;++j)if(entries[j].conflicts(entries[i]))return false;
        }
        return true;
    }
    int index(const Record& id)const{
        for(unsigned i=0;i<count;++i)if(entries[i].same(id))return int(i);
        return -1;
    }
    bool accept(const Record& id){
        if(!id.valid()||count>=maximum||history.spend>uint64_t(INT64_MAX)-id.paid)return false;
        for(unsigned i=0;i<count;++i)if(entries[i].conflicts(id))return false;
        entries[count++]=id;history.purchased(id.paid);return true;
    }
    bool erase(const Record& id){
        auto i=index(id);if(i<0)return false;
        entries[i]=entries[--count];entries[count]={};return true;
    }
};
static_assert(sizeof(Record)==32&&sizeof(Ledger)==3096);
inline int offer(int price,int repair){
    if(price<=0||price>100000000||repair<0)return 0;
    return std::max(0,int((int64_t(price)*7+5)/10)-repair);
}
template<class Vehicle> Record identity(const Vehicle& v,unsigned paid=0){
    Record r{};std::memcpy(r.guid,v.row.guid.words,16);
    r.item=v.row.item;r.serial=v.setup.serial();r.key=v.setup.key();r.paid=paid;return r;
}
}
