#pragma once
#include "dealer_loyalty.h"

namespace dealerui {
struct Bay {const char* name; unsigned number;};
struct Owned {uint64_t model; uint32_t serial; int paid,offer; const char* reason; Bay parked{};};
struct Info {
    carma::History history{};
    int balance=-1;
    bool ready=false,garage=false,busy=false,pad=false;
    const char* status=nullptr;
    const char* storageBlock=nullptr;
    Bay bays[96]{};
    unsigned free=0;
    Owned owned[96]{};
    unsigned count=0;
    uint64_t revision=0;
};
struct Action {
    uint64_t model=0;
    uint32_t serial=0;
    unsigned bay=0;
    int price=0;
    uint64_t revision=0;
    unsigned finish=0;
};

namespace ui {
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;

constexpr unsigned limit=96, visible=7;
constexpr uint32_t noSerial=UINT32_MAX;
enum class Page { types, sections, vehicles, detail, garages, buy, purchases, sell, receipt };

struct Range {unsigned from=0,to=0; unsigned size()const{return to-from;}};
constexpr unsigned stocks=std::size(dealer::stock);

struct Groups {
    Range ranges[stocks]{};
    unsigned count=0;
    Groups(Range pool,bool byType){
        for(unsigned i=pool.from;i<pool.to;){
            const unsigned first=i++;
            const auto& item=dealer::stock[first];
            const auto* name=byType?item.category:item.section;
            while(i<pool.to){
                const auto& next=dealer::stock[i];
                if(std::strcmp(name,byType?next.category:next.section))break;
                ++i;
            }
            ranges[count++]={first,i};
        }
    }
};

const Groups& types(){
    static const Groups groups({0,stocks},true);
    return groups;
}
const char* name(uint64_t model){
    const auto* car=catalog(model);
    return car?car->title:"Vehicle";
}
bool has(const char* text){return text&&*text;}
unsigned bays(const Info& i){return std::min(i.free,limit);}
unsigned owned(const Info& i){return std::min(i.count,limit);}
unsigned bound(unsigned row,unsigned count){return count?std::min(row,count-1):0;}
const Bay& garage(const Info& i,unsigned row){return i.bays[bound(row,bays(i))];}
const Owned& purchase(const Info& i,unsigned row){return i.owned[bound(row,owned(i))];}
const char* garageName(const Bay& bay){return has(bay.name)?bay.name:"Purchased garage";}

template<size_t N> void purchaseRef(char (&text)[N],const Info& info,unsigned row){
    const auto serial=purchase(info,row).serial;
    if(!serial||serial==noSerial){text[0]=0;return;}
    const auto shortId=serial%10000;
    unsigned duplicates=0,rank=1;
    for(unsigned j=0;j<owned(info);++j){
        const auto other=info.owned[j].serial;
        if(j==row||!other||other==noSerial||other%10000!=shortId)continue;
        ++duplicates;
        if(other<serial||(other==serial&&j<row))++rank;
    }
    if(duplicates)std::snprintf(text,N,"Ref %04u-%u",shortId,rank);
    else std::snprintf(text,N,"Ref %04u",shortId);
}
bool earlierPurchase(const Owned& a,const Owned& b){
    const auto title=[](uint64_t model){
        const auto* t=name(model);
        return std::strlen(t)>4&&t[0]==39&&t[1]>='0'&&t[1]<='9'&&t[2]>='0'&&t[2]<='9'&&t[3]==' '?t+4:t;
    };
    const int order=std::strcmp(title(a.model),title(b.model));
    if(order)return order<0;
    const int full=std::strcmp(name(a.model),name(b.model));
    if(full)return full<0;
    if(a.serial%10000!=b.serial%10000)return a.serial%10000<b.serial%10000;
    return a.serial<b.serial;
}
bool samePurchaseName(const Info& info,unsigned row){
    const auto* title=name(info.owned[row].model);
    for(unsigned j=0;j<owned(info);++j)
        if(j!=row&&!std::strcmp(title,name(info.owned[j].model)))return true;
    return false;
}

struct Review {
    Action action{};
    int balance=-1;
    unsigned bayNumber=0;
    char bayName[112]{};
    char vehicleRef[24]{};
};

struct Navigation {
    Page page=Page::types;
    unsigned type=0,section=0,car=0,finish=0,bay=0,record=0;
    unsigned reviewRow=0;
    uint32_t selectedSerial=0;
    Review review{};
    bool selling=false;
    uint64_t session=0;

    const Range& category()const{return types().ranges[bound(type,types().count)];}
    Groups sections()const{return Groups(category(),false);}
    Range listing()const{
        const auto groups=sections();
        return groups.ranges[bound(section,groups.count)];
    }
    const dealer::Listing& stock()const{
        const auto group=listing();
        return dealer::stock[group.from+bound(car,group.size())];
    }
    void sync(const Info& info){
        if((page==Page::purchases||page==Page::sell)&&selectedSerial&&purchase(info,record).serial!=selectedSerial){
            for(unsigned i=0;i<owned(info);++i)if(info.owned[i].serial==selectedSerial){
                record=i;
                break;
            }
        }
        record=bound(record,owned(info));
        if(page==Page::purchases)selectedSerial=purchase(info,record).serial;
        if(page==Page::garages)bay=bound(bay,bays(info));
    }
    bool back(const Info& info,Action& action){
        switch(page){
            case Page::types:return false;
            case Page::sections:case Page::purchases:page=Page::types;break;
            case Page::vehicles:page=sections().count>1?Page::sections:Page::types;break;
            case Page::detail:page=Page::vehicles;break;
            case Page::garages:page=Page::detail;break;
            case Page::buy:page=Page::garages;break;
            case Page::sell:page=Page::purchases;break;
            case Page::receipt:
                if(info.busy||!has(info.status))return true;
                action={0,noSerial};
                page=selling?Page::purchases:Page::vehicles;
                break;
        }
        return true;
    }
    void move(int amount,const Info& info){
        auto step=[&](unsigned& n,unsigned count){
            if(!count)return;
            const auto current=int(bound(n,count));
            n=unsigned(std::clamp(current+amount,0,int(count-1)));
        };
        switch(page){
            case Page::types:step(type,types().count+1);break;
            case Page::sections:step(section,sections().count);break;
            case Page::vehicles:step(car,listing().size());break;
            case Page::detail:
                finish=unsigned((int(finish)+int(std::size(dealer::finishes))+amount)%int(std::size(dealer::finishes)));
                break;
            case Page::garages:step(bay,bays(info));break;
            case Page::purchases:
                step(record,owned(info));selectedSerial=purchase(info,record).serial;break;
            case Page::buy:step(reviewRow,5);break;
            case Page::sell:step(reviewRow,4);break;
            case Page::receipt:break;
        }
    }
    const char* buyBlock(const Info& i)const{
        if(i.busy)return "A transaction is already in progress.";
        if(i.ready&&!i.garage)return "Purchase a garage before placing an order.";
        if(i.balance<0)return "BuckMe is currently unavailable.";
        if(!i.ready)return "Checking your garages.";
        if(stock().memberPrice&&!i.history.premium())return "Carma Premium required. Spend $1,000,000 in Carma to unlock.";
        if(i.storageBlock)return i.storageBlock;
        if(!bays(i))return "Free up a bay in a purchased garage.";
        if(i.balance<stock().total(i.history.premium()))return "Insufficient BuckMe funds.";
        return nullptr;
    }
    const char* sellBlock(const Info& i,const Owned& o)const{
        if(i.busy)return "A transaction is already in progress.";
        if(!i.ready)return "Checking your garages.";
        if(i.balance<0)return "BuckMe is currently unavailable.";
        if(has(o.reason))return o.reason;
        if(!o.model||!o.serial||o.serial==noSerial||o.offer<=0)
            return "Park this vehicle in an eligible garage for buyback.";
        if(int64_t(i.balance)+o.offer>INT32_MAX)return "BuckMe cannot receive this amount.";
        return nullptr;
    }
    const char* changed(const Info& i)const{
        if(i.busy)return "A transaction is already in progress.";
        if((page==Page::buy&&(finish!=review.action.finish||stock().model!=review.action.model))||
           i.revision!=review.action.revision||i.balance!=review.balance)
            return "The account or inventory changed. Go back and review again.";
        if(page==Page::sell){
            const auto& o=purchase(i,record);
            if(o.model!=review.action.model||o.serial!=review.action.serial||o.offer!=review.action.price)
                return "The buyback offer changed. Go back and review again.";
            return sellBlock(i,o);
        }
        if(auto reason=buyBlock(i))return reason;
        if(review.action.price!=stock().total(i.history.premium()))return "The price changed. Review the order again.";
        const auto& b=garage(i,review.action.bay);
        if(review.action.bay>=bays(i)||b.number!=review.bayNumber||
           std::strcmp(garageName(b),review.bayName))
            return "The garage bay changed. Go back and review again.";
        return nullptr;
    }
    Action accept(const Info& i){
        switch(page){
            case Page::types:
                if(type==types().count){page=Page::purchases;break;}
                section=car=0;page=sections().count>1?Page::sections:Page::vehicles;break;
            case Page::sections:car=0;page=Page::vehicles;break;
            case Page::vehicles:finish=0;page=Page::detail;break;
            case Page::detail:
                if(!buyBlock(i)){bay=0;page=Page::garages;}
                break;
            case Page::garages:
                if(buyBlock(i))break;
                review={};review.balance=i.balance;
                review.action={stock().model,0,bay,stock().total(i.history.premium()),i.revision,finish};
                review.bayNumber=garage(i,bay).number;
                std::snprintf(review.bayName,sizeof review.bayName,"%s",garageName(garage(i,bay)));
                reviewRow=4;page=Page::buy;break;
            case Page::purchases: {
                const auto& o=purchase(i,record);
                if(!owned(i)||sellBlock(i,o))break;
                review={};review.balance=i.balance;
                selectedSerial=o.serial;
                review.action={o.model,o.serial,0,o.offer,i.revision};
                review.bayNumber=o.parked.number;
                if(review.bayNumber)
                    std::snprintf(review.bayName,sizeof review.bayName,"%s",garageName(o.parked));
                purchaseRef(review.vehicleRef,i,record);
                reviewRow=3;page=Page::sell;break;
            }
            case Page::buy:case Page::sell:
                if(reviewRow!=(page==Page::sell?3u:4u)||changed(i))break;
                selling=page==Page::sell;
                page=Page::receipt;
                return review.action;
            case Page::receipt:
                if(!i.busy&&has(i.status)){
                    page=selling?Page::purchases:Page::vehicles;
                    return {0,noSerial};
                }
                break;
        }
        return {};
    }
    uint64_t portrait(const Info& i)const{
        switch(page){
            case Page::vehicles:case Page::detail:case Page::garages:return stock().model;
            case Page::purchases:return owned(i)?purchase(i,record).model:0;
            case Page::buy:case Page::sell:case Page::receipt:return review.action.model;
            default:return 0;
        }
    }
    void neighbors(const Info& i)const{
        uint64_t ids[4]{};
        unsigned n=0;
        if(page==Page::vehicles){
            const auto group=listing();
            for(unsigned gap:{1u,2u}){
                if(car+gap<group.size())ids[n++]=dealer::stock[group.from+car+gap].model;
                if(car>=gap)ids[n++]=dealer::stock[group.from+car-gap].model;
            }
        }
        if(page==Page::purchases){
            for(unsigned gap:{1u,2u}){
                if(record+gap<owned(i))ids[n++]=i.owned[record+gap].model;
                if(record>=gap)ids[n++]=i.owned[record-gap].model;
            }
        }
        if(n)portraits::cache.neighbors(ids,n);
    }
};

// All strings are copied during tick. Info can change or be destroyed as
// soon as tick returns and is never read by the overlay callback.
struct Screen {
    showroom::Receipt receipt=showroom::Receipt::none;
    char heading[80]{},trail[160]{},category[80]{},model[112]{},notice[160]{},action[64]{};
    char labels[visible][112]{},values[visible][48]{};
    unsigned selected=0,top=0,count=0;
    int balance=-1,price=0,buyback=0,spaces=-1;
    bool pad=false,alert=false;
    uint64_t photo=0;
    const dealer::Specs* specs=nullptr;
    int finish=-1,original=0;
    uint64_t spend=0;bool accountReady=false;
    bool checkout=false,listing=false;
    unsigned features=0,groupSize=0;
    const dealer::Listing* picks[3]{};
    void feature(Range range){
        groupSize=range.size();features=std::min(3u,groupSize);
        for(unsigned j=0;j<features;++j){
            unsigned offset=features==3?(j==0?range.size()/2:j==1?0:range.size()-1):j;
            picks[j]=&dealer::stock[range.from+offset];
        }
    }

    template<size_t N> static void copy(char (&out)[N],const char* s){
        if(!s){out[0]=0;return;}
        const auto len=std::min(N-1,std::strlen(s));
        size_t end=len;
        while(end&&(static_cast<unsigned char>(s[end])&0xc0)==0x80)--end;
        std::memcpy(out,s,end);
        out[end]=0;
    }
    void window(unsigned n,unsigned index){
        count=n;
        index=bound(index,n);
        top=count>visible&&index>=4?std::min(count-visible,index-3):0;
        selected=index-top;
    }
    unsigned shown()const{return std::min(visible,count-top);}
    void row(unsigned place,const char* label,const char* value=nullptr){
        copy(labels[place],label);copy(values[place],value);
    }
    void money(unsigned place,const char* label,int value){
        row(place,label,value>=0?invoice::Dollars(unsigned(value)).s:"Unavailable");
    }
    void hint(const char* label,const char* blocked=nullptr){
        alert=has(blocked);
        copy(notice,alert?blocked:label);
    }
    bool same(const Screen& s)const{
        if(receipt!=s.receipt||original!=s.original||spend!=s.spend||accountReady!=s.accountReady)return false;
        if(specs!=s.specs||listing!=s.listing||finish!=s.finish||checkout!=s.checkout||groupSize!=s.groupSize||features!=s.features||
           !std::equal(picks,picks+3,s.picks))return false;
        if(selected!=s.selected||top!=s.top||count!=s.count||balance!=s.balance||price!=s.price||
           buyback!=s.buyback||spaces!=s.spaces||pad!=s.pad||alert!=s.alert||photo!=s.photo||
           std::strcmp(heading,s.heading)||std::strcmp(trail,s.trail)||std::strcmp(category,s.category)||
           std::strcmp(model,s.model)||std::strcmp(notice,s.notice)||std::strcmp(action,s.action))return false;
        for(unsigned n=0;n<shown();++n){
            if(std::strcmp(labels[n],s.labels[n])||std::strcmp(values[n],s.values[n]))return false;
        }
        return true;
    }
    showroom::View view(const portraits::Picture& picture,const portraits::Picture* samples=nullptr)const{
        showroom::View v{};
        v.receipt=receipt;v.heading=heading;v.trail=trail;v.category=category;v.model=model;v.notice=notice;v.action=action;
        for(unsigned i=0;i<shown();++i){v.labels[i]=labels[i];v.values[i]=values[i];}
        v.selected=selected;v.top=top;v.count=count;v.balance=balance;v.price=price;v.buyback=buyback;
        v.spaces=spaces;v.pad=pad;v.alert=alert;
        v.original=original;v.spend=spend;v.accountReady=accountReady;
        v.listing=listing;v.specs=specs;v.finish=finish;v.checkout=checkout;v.features=features;v.groupSize=groupSize;
        for(unsigned j=0;j<features;++j){
            v.names[j]=name(picks[j]->model);v.totals[j]=picks[j]->total(spend>=carma::threshold);
            if(samples&&samples[j])v.samples[j]={const_cast<uint32_t*>(samples[j]->bgra.data()),
                samples[j]->width,samples[j]->height};
        }
        if(picture)v.photo={const_cast<uint32_t*>(picture->bgra.data()),picture->width,picture->height};
        return v;
    }
};

Screen describe(const Navigation& n,const Info& i){
    Screen s{};
    s.balance=i.balance;s.spaces=i.ready?int(bays(i)):-1;s.pad=i.pad;s.photo=n.portrait(i);
    const auto& item=n.stock();
    s.spend=i.history.spend;s.accountReady=i.ready;
    if((item.memberPrice||i.history.premium())&&(n.page==Page::detail||n.page==Page::vehicles||
       n.page==Page::garages||n.page==Page::buy))s.original=item.price;
    const auto& o=purchase(i,n.record);
    if(s.photo)Screen::copy(s.model,name(s.photo));
    if(auto* entry=dealer::listing(s.photo))
        std::snprintf(s.category,sizeof s.category,"%s  /  %s",entry->category,entry->section);
    switch(n.page){
        case Page::types: {
            Screen::copy(s.heading,"Shop by type");Screen::copy(s.trail,"Carma  /  Showroom");
            s.window(types().count+1,n.type);
            for(unsigned row=0;row<s.shown();++row){
                const unsigned index=s.top+row;
                if(index==types().count){s.row(row,"My purchases");continue;}
                const auto group=types().ranges[index];
                s.row(row,dealer::stock[group.from].category);
                std::snprintf(s.values[row],sizeof s.values[row],"%u",group.size());
            }
            if(n.type==types().count){
                Screen::copy(s.category,"My purchases");
                s.hint("View orders and available buyback offers.");
                Screen::copy(s.action,"View purchases");
            }else{
                Screen::copy(s.category,dealer::stock[n.category().from].category);
                s.feature(n.category());
                s.hint("Tax included. Clean title guaranteed.");
                Screen::copy(s.action,"Browse");
            }
            break;
        }
        case Page::sections: {
            const auto groups=n.sections();
            Screen::copy(s.heading,item.category);Screen::copy(s.trail,"Carma  /  Shop by type");
            s.window(groups.count,n.section);
            for(unsigned row=0;row<s.shown();++row){
                const auto group=groups.ranges[s.top+row];
                s.row(row,dealer::stock[group.from].section);
                std::snprintf(s.values[row],sizeof s.values[row],"%u",group.size());
            }
            Screen::copy(s.category,item.section);
            s.feature(n.listing());
            s.hint("Tax included. Clean title guaranteed.");
            Screen::copy(s.action,"Browse");
            break;
        }
        case Page::vehicles: {
            const auto group=n.listing();
            Screen::copy(s.heading,item.section);
            std::snprintf(s.trail,sizeof s.trail,"Carma  /  %s",item.category);
            s.listing=true;s.specs=&dealer::specs[&item-dealer::stock];
            s.window(group.size(),n.car);s.price=item.total(i.history.premium());s.buyback=(s.price*7+5)/10;
            for(unsigned row=0;row<s.shown();++row){
                const auto& entry=dealer::stock[group.from+s.top+row];
                s.money(row,name(entry.model),entry.total(i.history.premium()));
            }
            if(item.memberPrice||i.history.premium()){
                std::snprintf(s.notice,sizeof s.notice,"Carma Premium  /  List %s  /  Member %s",
                    invoice::Dollars(item.price).s,invoice::Dollars(item.total(i.history.premium())).s);
            }else s.hint("Prices include paint and tax. Lowest price first.");
            Screen::copy(s.action,"View vehicle");
            break;
        }
        case Page::detail: {
            Screen::copy(s.heading,s.model);
            std::snprintf(s.trail,sizeof s.trail,"Carma  /  %s  /  %s  /  Details",item.category,item.section);
            s.price=item.total(i.history.premium());s.buyback=(s.price*7+5)/10;s.finish=int(n.finish);
            s.specs=&dealer::specs[&item-dealer::stock];
            const auto* blocked=n.buyBlock(i);
            s.hint(n.finish?"Body paint included. Trim and graphics stay the same.":
                   "Dealer choice keeps the car’s original color. It may differ from the photo.",blocked);
            if(item.memberPrice&&i.ready&&!i.history.premium()){
                s.alert=true;
                std::snprintf(s.notice,sizeof s.notice,"Premium required. Spend %s more at Carma to unlock.",
                    invoice::Dollars(i.history.remaining()).s);
            }
            if(!blocked)Screen::copy(s.action,"Choose garage");
            break;
        }
        case Page::garages: {
            s.finish=int(n.finish);Screen::copy(s.heading,"Choose a garage");
            std::snprintf(s.trail,sizeof s.trail,"Carma  /  %s  /  %s  /  Garage",item.category,item.section);
            s.window(bays(i),n.bay);s.price=item.total(i.history.premium());s.buyback=(s.price*7+5)/10;
            for(unsigned row=0;row<s.shown();++row){
                const auto& b=i.bays[s.top+row];
                s.row(row,garageName(b));
                auto& label=s.labels[row];
                constexpr char suffix[]=" Garage";
                constexpr char generated[]="Purchased Garage (";
                const auto len=std::strlen(label);
                const auto suffixLen=sizeof suffix-1;
                const auto prefixLen=sizeof generated-1;
                if(len>suffixLen&&!std::strcmp(label+len-suffixLen,suffix)){
                    label[len-suffixLen]=0;
                }else if(len>prefixLen&&!std::strncmp(label,generated,prefixLen)&&label[len-1]==')'){
                    // Keep the fallback garage key visible without the long prefix.
                    constexpr char prefix[]="Garage ";
                    constexpr auto head=sizeof prefix-1;
                    const auto keyLen=len-prefixLen-1;
                    std::memmove(label+head,label+prefixLen,keyLen);
                    std::memcpy(label,prefix,head);
                    label[head+keyLen]=0;
                }
                std::snprintf(s.values[row],sizeof s.values[row],"Bay %u",b.number);
            }
            const auto* blocked=n.buyBlock(i);
            s.hint("Choose an open bay for your vehicle.",blocked);
            if(!blocked)Screen::copy(s.action,"Review order");
            break;
        }
        case Page::buy:case Page::sell: {
            const bool sell=n.page==Page::sell;
            const auto& r=n.review;
            Screen::copy(s.heading,sell?"Review buyback":"Review order");
            Screen::copy(s.trail,sell?"Carma  /  My purchases":"Carma  /  Garage  /  Checkout");
            s.price=sell?o.paid:r.action.price;s.buyback=sell?0:(r.action.price*7+5)/10;
            s.window(sell?4:5,n.reviewRow);
            s.money(0,"BuckMe before",r.balance);
            if(!sell){s.checkout=true;s.finish=int(r.action.finish);}
            const int end=static_cast<int>(sell?int64_t(r.balance)+r.action.price:r.balance-r.action.price);
            s.money(1,"BuckMe after",end);
            s.money(2,sell?"Buyback offer":"Purchase price",r.action.price);
            if(sell){
                s.row(3,"Confirm buyback",r.vehicleRef);
                if(r.bayNumber)std::snprintf(s.category,sizeof s.category,"%.55s  /  Bay %u",r.bayName,r.bayNumber);
            }
            else{
                s.row(3,r.bayName);
                std::snprintf(s.values[3],sizeof s.values[3],"Bay %u",r.bayNumber);
                s.row(4,"Place order");
            }
            const auto* blocked=n.changed(i);
            const bool confirm=n.reviewRow==(sell?3u:4u);
            const auto* tip=sell?
                (confirm?"Confirm to release the vehicle from your garage.":"Select Confirm buyback to continue."):
                (confirm?"Confirm to pay and store this vehicle.":"Select the BuckMe button to pay.");
            s.hint(tip,blocked);
            if(!blocked&&confirm&&!sell&&s.original>s.price)
                std::snprintf(s.notice,sizeof s.notice,"Carma Premium saves you %s. Tax included.",
                    invoice::Dollars(s.original-s.price).s);
            if(!blocked&&confirm){
                std::snprintf(s.action,sizeof s.action,"%s %s",sell?"Accept":"Pay",invoice::Dollars(r.action.price).s);
            }
            break;
        }
        case Page::purchases: {
            Screen::copy(s.heading,"My purchases");Screen::copy(s.trail,"Carma  /  Showroom");
            s.window(owned(i),n.record);s.price=o.paid;
            if(owned(i)&&o.parked.number)
                std::snprintf(s.category,sizeof s.category,"%.55s  /  Bay %u",garageName(o.parked),o.parked.number);
            for(unsigned row=0;row<s.shown();++row){
                const auto index=s.top+row;
                s.row(row,name(i.owned[index].model));
                if(samePurchaseName(i,index))purchaseRef(s.values[row],i,index);
            }
            if(!owned(i))s.hint(i.ready?"Your Carma purchases will appear here.":"Checking your garages.");
            else{
                const auto* blocked=n.sellBlock(i,o);
                if(blocked)s.hint(nullptr,blocked);
                else{
                    std::snprintf(s.notice,sizeof s.notice,"Current buyback offer is %s.",
                        invoice::Dollars(unsigned(o.offer)).s);
                    Screen::copy(s.action,"Review buyback");
                }
            }
            break;
        }
        case Page::receipt:
            Screen::copy(s.heading,n.selling?"Buyback status":"Order status");
            Screen::copy(s.trail,"Carma  /  My purchases");
            s.window(3,0);
            s.receipt=showroom::Receipt::checking;
            s.money(0,n.selling?"Buyback quote":"Order total",n.review.action.price);
            s.money(1,"BuckMe balance",i.balance);
            if(n.selling){
                s.row(2,"Registration",n.review.vehicleRef);
            }else{
                s.finish=int(n.review.action.finish);
                s.row(2,n.review.bayName);
                std::snprintf(s.values[2],sizeof s.values[2],"Bay %u",n.review.bayNumber);
            }
            s.hint(has(i.status)?i.status:n.selling?"Checking the buyback.":"Checking the order.");
            if(!i.busy&&has(i.status)){
                const bool parked=!n.selling&&!std::strncmp(i.status,"Parked.",7);
                const bool credit=n.selling&&!std::strncmp(i.status,"Vehicle returned.",17);
                s.receipt=parked?showroom::Receipt::paid:credit?showroom::Receipt::credited:showroom::Receipt::attention;
                s.alert=!parked&&!credit;
                if(parked)s.hint("Thanks for choosing Carma. Try to keep it clean.");
                if(credit)s.hint("Thanks for the keys. See you next payday.");
                if(parked&&i.ready&&n.review.action.price>0&&i.history.spend>=unsigned(n.review.action.price)){
                    auto hit=carma::crossed(i.history.spend-unsigned(n.review.action.price),i.history.spend);
                    if(hit==carma::Milestone::premium)s.hint("Parked. Both drivers get 15% off from the next order.");
                    if(hit==carma::Milestone::halfway)s.hint("Parked. Shared purchases passed $500,000. Halfway to Premium!");
                }
                Screen::copy(s.action,"Continue");
            }
            break;
    }
    return s;
}

struct Press {uint32_t key=0;uint64_t stamp=0;};

struct Inputs {
    std::mutex lock;
    std::atomic<uint64_t> opened{0};
    std::atomic<uint64_t> shown{0};
    uint64_t next=0,stamp=0,brand=0;
    Clock::time_point start{};
    Press presses[16]{};
    unsigned count=0;
    bool root=true,confirmable=false;
} inputs;

struct Destination {
    Page page=Page::types;
    unsigned row=0;
    uint64_t photo=0;
};
struct Texture {
    Destination destination{};
    std::mutex lock;
    uint32_t rgba[2][showroom::width*showroom::height]{};
    unsigned index=0;
    uint64_t token=0,stamp=0;
    Clock::time_point start{};
    uint32_t canvas=0;
    uint64_t uploaded=0;
} texture;

struct Scene {
    Navigation nav{};
    Screen previous{};
    portraits::Picture photo{},samples[3]{};
    uint64_t model=0,stamp=0;
    bool painted=false,rendered=false;
} scene;
std::atomic<uint32_t> id{0};
bool prepared=false,tried=false;
uint32_t phoneArt[512*1024]{};
uint32_t phoneIcon[showroom::iconSize*showroom::iconSize]{};

bool paintBrand(){
    return api->phone.paint(api->phone.ctx,id.load(),reinterpret_cast<const uint8_t*>(phoneArt),sizeof phoneArt);
}
void invalidate(){
    std::lock_guard<std::mutex> lock(inputs.lock);
    inputs.opened.store(0);inputs.count=0;inputs.root=true;inputs.confirmable=false;inputs.stamp=0;
}
void opened(uintptr_t){
    uint64_t token=0;
    {
        std::lock_guard<std::mutex> lock(inputs.lock);
        inputs.start=Clock::now();
        inputs.count=0;inputs.root=true;inputs.confirmable=false;inputs.stamp=0;
        token=++inputs.next;
        inputs.opened.store(token);
    }
    if(paintBrand()){
        std::lock_guard<std::mutex> lock(inputs.lock);
        if(inputs.opened.load()==token)inputs.brand=token;
    }
}
void closed(uintptr_t,uint32_t){invalidate();}
bool press(uintptr_t,uint32_t key,bool again){
    std::lock_guard<std::mutex> lock(inputs.lock);
    if(!inputs.opened.load())return false;
    if(Clock::now()-inputs.start<180ms)return true;
    if(key==PENGVIN_PHONE_BACK){
        if(again)return true;
        if(inputs.root&&!inputs.count){
            inputs.opened.store(0);
            inputs.stamp=0;
            return false;
        }
    }else{
        if(key!=PENGVIN_PHONE_UP&&key!=PENGVIN_PHONE_DOWN&&key!=PENGVIN_PHONE_ACCEPT&&
           key!=PENGVIN_PHONE_LEFT&&key!=PENGVIN_PHONE_RIGHT)return true;
        if(key==PENGVIN_PHONE_ACCEPT&&(again||!inputs.confirmable||inputs.shown.load()!=inputs.stamp))
            return true;
        if(!inputs.stamp)return true;
    }
    if(inputs.count<std::size(inputs.presses))inputs.presses[inputs.count++]={key,inputs.stamp};
    return true;
}
void wheel(uintptr_t,int32_t n){
    const auto key=n>0?PENGVIN_PHONE_UP:PENGVIN_PHONE_DOWN;
    const int steps=n>0?std::min(n,4):std::min<int64_t>(-int64_t(n),4);
    for(int i=0;i<steps;++i)press(0,key,true);
}
bool brand(){
    showroom::art::Surface screen(phoneArt,512,1024);
    if(!screen.ready()||!showroom::icon(phoneIcon))return false;
    showroom::art::Page(screen.ctx).launch();
    return screen.finish();
}
void add(){
    pengvin_phone_app_t app{};
    app.size=sizeof app;app.flags=0;
    app.key=PENGVIN_UTF8_LIT("carma");app.name=PENGVIN_UTF8_LIT("Carma");
    app.icon=reinterpret_cast<const uint8_t*>(phoneIcon);
    app.icon_width=app.icon_height=showroom::iconSize;
    app.on_opened=opened;app.on_press=press;app.on_wheel=wheel;app.on_closed=closed;
    tried=true;
    id=api->phone.add(api->phone.ctx,&app);
}
void remove(){
    // Phone.remove waits for callbacks. Do not hold the input lock here.
    invalidate();
    if(id)api->phone.remove(api->phone.ctx,id);
    id=0;tried=false;scene={};
}
void frame(const Screen& s,const Navigation& n,const Info& info,Clock::time_point start){
    if(!scene.painted)scene.painted=paintBrand();
    auto photo=scene.photo;
    if(scene.model!=s.photo){
        scene.model=s.photo;
        scene.photo.reset();
        photo=portraits::cache.get(s.photo);
        n.neighbors(info);
    }else if(s.photo&&!photo)photo=portraits::cache.get(s.photo);
    bool changed=false;
    if(s.features&&(!scene.rendered||s.picks[0]!=scene.previous.picks[0])){
        uint64_t models[3]{};
        for(unsigned j=0;j<s.features;++j)models[j]=s.picks[j]->model;
        portraits::cache.neighbors(models,s.features);
    }
    for(unsigned j=0;j<3;++j){
        if(s.picks[j]!=scene.previous.picks[j])scene.samples[j].reset();
        if(s.picks[j]&&!scene.samples[j]){
            scene.samples[j]=portraits::cache.get(s.picks[j]->model);
            changed|=bool(scene.samples[j]);
        }
    }
    if(!changed&&scene.rendered&&scene.previous.same(s)&&photo==scene.photo)return;

    // Only tick writes pixels. Overlay uploads the published buffer under
    // the lock while tick renders the other, without holding that lock.
    const unsigned slot=1-texture.index;
    if(!showroom::render(s.view(photo,scene.samples),texture.rgba[slot]))return;
    uint64_t stamp=0;
    {
        std::lock_guard<std::mutex> lock(texture.lock);
        texture.destination={n.page,s.top+s.selected,s.photo};
        texture.index=slot;texture.token=n.session;texture.start=start;
        stamp=++texture.stamp;
    }
    {
        std::lock_guard<std::mutex> lock(inputs.lock);
        if(inputs.opened.load()==n.session){
            inputs.stamp=stamp;
            inputs.confirmable=has(s.action);
        }
    }
    scene.previous=s;scene.photo=std::move(photo);scene.rendered=true;scene.stamp=stamp;
}
} // namespace ui

bool install(){
    using namespace ui;
    if(!api||!api->phone.prepare||!api->phone.add||!api->phone.paint||!api->phone.remove)return false;
    prepared=api->phone.prepare(api->phone.ctx)&&brand();
    if(prepared){
        void prepareTransition();
        prepareTransition();
    }
    return prepared;
}

void shutdown(){
    ui::remove();
    ui::prepared=false;
}

void reset(){
    using namespace ui;
    if(inputs.opened.load()&&id){
        invalidate();
        if(api->phone.close)api->phone.close(api->phone.ctx,id);
        else remove();
    }
    scene={};
}

bool open(){return ui::inputs.opened.load()!=0;}

Action tick(const Info& info,bool enabled){
    using namespace ui;
    if(!enabled){
        if(tried)remove();
        return {};
    }
    if(!prepared)return {};
    if(!tried)add();
    const auto token=inputs.opened.load();
    if(!id||!token)return {};

    Press presses[std::size(inputs.presses)]{};
    unsigned count=0;
    Clock::time_point start{};
    bool brandReady=false;
    {
        std::lock_guard<std::mutex> lock(inputs.lock);
        if(inputs.opened.load()!=token)return {};
        count=inputs.count;start=inputs.start;
        brandReady=inputs.brand==token;
        std::copy_n(inputs.presses,count,presses);inputs.count=0;
    }
    if(scene.nav.session!=token){scene={};scene.nav.session=token;scene.painted=brandReady;}
    auto& n=scene.nav;
    n.sync(info);
    Action action{};
    for(unsigned i=0;i<count;++i){
        const auto key=presses[i].key;
        if(key==PENGVIN_PHONE_LEFT||key==PENGVIN_PHONE_RIGHT){
            if(n.page==Page::detail)n.move(key==PENGVIN_PHONE_LEFT?-1:1,info);
            continue;
        }
        if(key==PENGVIN_PHONE_UP||key==PENGVIN_PHONE_DOWN){
            n.move(key==PENGVIN_PHONE_UP?-1:1,info);
            continue;
        }
        if(key==PENGVIN_PHONE_BACK){
            if(!n.back(info,action)){
                reset();
                return {};
            }
        }else if(key==PENGVIN_PHONE_ACCEPT){
            // Accept belongs to the displayed frame. Discard it after
            // a queued move or if another thread queued it on an old page.
            if(i==0&&presses[i].stamp==scene.stamp)action=n.accept(info);
        }
        break;
    }
    {
        std::lock_guard<std::mutex> lock(inputs.lock);
        if(inputs.opened.load()!=token)return {};
        inputs.root=n.page==Page::types;
    }
    frame(describe(n,info),n,info,start);
    return action;
}

#include "dealer_transition.h"

} // namespace dealerui
