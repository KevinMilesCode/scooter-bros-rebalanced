#include "main.cpp"
#include <cassert>
#include <iostream>

namespace {
#include "dealer_buyback.h"

namespace buybackTest {
constexpr uint32_t owner=0xc0000003u, targetItem=0x893f984bu, property=0x846ae545u;
constexpr U image=0x10000000, table=0x60000000, stock=0x61000000, setups=0x62000000,
            damagePool=0x63000000, damageRow=damagePool+128, damageList=damagePool+512;
constexpr Ref player{101,3}, live{999,7};
unsigned removals=0,credits=0,debits=0,objectives=0,toasts=0;
bool onPhone=false,occupied=false;
const char* lastMessage=nullptr;
int balance=70000;
bool target=true,changed=false,hideCargo=false,hasCargo=false,loaded=false,rejectRemoval=false,
     creditDelayed=false,validStock=true,storedDamage=false;
bool switchingDriver=false,switchedDriver=false,otherInventory=false,balanceAvailable=true;
uint32_t repairFlag=0,storedStatus=0x20;
pengvin_host_api_t host{};
vise_host_api_v1 vise{};
dealer::Buyback buyback{};

fleet::Guid guid(uint32_t n){return {{0x80000000u,0,0,n}};}

fleet::Row itemRow(uint32_t id){
    switch(id){
        case 1:return {guid(1),0x48c58e62u,{},0xa1212100u};
        case 2:return {guid(2),0xbad2e902u,guid(1),0x7802a00fu};
        case 3:return {guid(3),property,guid(2),0xe99f1e83u};
        case 4:return {guid(4),0xdeadbeefu,guid(3),0x8d67a626u};
        case 5:return {guid(5),0x87d55cdeu,guid(4),0x48c26615u};
        case 6:return {guid(6),targetItem,guid(5),dealer::bays[0]};
        case 7:return {guid(7),0x9414ceb9u,guid(5),dealer::bays[1]};
        case 8:return {guid(8),0x53511513u,guid(6),0x23c538beu};
        case 9:return {guid(9),0x1001u,guid(8),0x1031u};
        default:assert(false);return {};
    }
}

unsigned child(unsigned parent,unsigned index){
    if(parent<=4)return index?0:parent+1;
    if(parent==5)return target?(index==0?6:index==1?7:0):(index==0?7:0);
    if(parent==6)return index||!target||!hasCargo?0:8;
    if(parent==8)return index||!hasCargo||hideCargo?0:9;
    return 0;
}

bool native(U id,const U* a,size_t n,U* out,size_t count){
    assert(count==2);
    out[0]=out[1]=0;
    auto write=[&](U addr,unsigned value){
        auto* item=reinterpret_cast<fleet::Reader::Item*>(addr);
        item->value=itemRow(value);
        item->scratch[2]=1;
        out[0]=1;
    };
    switch(id){
        case 0x6471F11FF69D8A77ULL:out[0]=player.a+unsigned(switchedDriver);out[1]=player.b;return true;
        case 0x5C09919CEC2DCB5DULL:out[0]=otherInventory?owner+1:owner;return true;
        case 0x966C9177B27F5C85ULL:out[0]=a[0]==owner;return true;
        case 0xE7A37576779202C1ULL:assert(n==5);write(a[4],1);return true;
        case 0xD4C7C4BB3265B7A0ULL:{
            const auto* key=reinterpret_cast<const fleet::Reader::Key*>(a[1]);
            if(auto value=child(key->value.words[3],unsigned(a[2])))write(a[3],value);
            return true;
        }
        case 0x4FC0409EFDA5E4E0ULL:{
            const auto* key=reinterpret_cast<const fleet::Reader::Key*>(a[1]);
            out[0]=setups+key->value.words[3]*128;
            return true;
        }
        case registry::getItem:{
            const auto* key=reinterpret_cast<const fleet::Reader::Key*>(a[1]);
            const unsigned value=key->value.words[3];
            if((value!=6||target)&&(value!=8||(target&&hasCargo))&&
               (value!=9||(target&&hasCargo&&!hideCargo)))write(a[2],value);
            return true;
        }
        case registry::requestRemoval:{
            assert(target&&n==2&&a[0]==owner);
            ++removals;
            if(rejectRemoval)return true;
            out[0]=1001;
            target=false;
            return true;
        }
        case 0x05DEF27D30079634ULL:
            assert(n==3);
            *reinterpret_cast<U*>(a[2])=table;
            return true;
        case 0xF4F4E615D069188DULL:case 0xE5D157829F6B52FEULL:
        case 0xAD6886E212DF34E0ULL:out[0]=switchingDriver;return true;
        case 0x18AFB44582A4E077ULL:case 0x6F9A64F38E2B40A7ULL:
        case 0x5729033625EDA6F2ULL:return true;
        case 0xD1F0E9882BD42914ULL:out[0]=a[0]!=live.a||loaded;return true;
        case 0x6DEF2C9A2589560CULL:out[0]=0x01a1ae9ab2380f78ULL;return true;
        default:assert(false);return false;
    }
}

bool memory(U addr,uint8_t* out,size_t n){
    auto put=[&](const auto& value){
        if(n!=sizeof value)return false;
        std::memcpy(out,&value,n);return true;
    };
    constexpr U stockRows=stock+128,costs=stock+256,amount=stock+512;
    if(addr==image+0x098F84A8||addr==image+0x09E40E38)return put(uint8_t(0));
    if(addr==table+16)return put(U(loaded));
    if(addr==table+40&&loaded)return put(live);
    if(addr==image+stockdb::indexRva)return put(stock);
    if(addr==stock+48)return put(stockRows);
    if(addr==stock+56)return put(uint16_t(1));
    if(addr==stockRows){
        if(n==4)return put(targetItem);
        stockdb::Item row{};row.key=targetItem;row.costs=costs;row.count=1;
        return put(row);
    }
    if(addr==costs){
        stockdb::Cost cost{};cost.kind=stockdb::buy;cost.units=1;cost.category=stockdb::type;
        cost.parts=amount;cost.count=cost.capacity=1;
        return put(cost);
    }
    if(addr==amount&&validStock)return put(stockdb::Part{stockdb::dollar,39500});
    if(storedDamage){
        constexpr uint8_t signature[]={0x41,0xf6,0xc0,1,0x75,0x3b,0xa8,0x40,0x74,0x0a};
        if(addr==image+0x57dfeaa)return put(signature);
        if(addr==image+stored::poolRva)return put(stored::Index{1,1,damagePool});
        if(addr==damagePool)return put(damageRow);
        if(addr==damageRow+16)return put(uint32_t(306));
        if(addr==damageRow){
            stored::State damage{};
            damage.flags=damage.kept=0xff;damage.key=306;damage.spec=0x1234;
            damage.damage={1,1,damageList};
            return put(damage);
        }
        if(addr==damageList){
            stored::Block block{};
            std::memset(block.control,0xff,sizeof block.control);
            block.control[0]=0x77;
            block.slot[0]={0x7570e9f7,46.077f};
            return put(block);
        }
    }
    for(unsigned i=6;i<=7;i++)if(addr==setups+i*128){
        fleet::Setup setup{};
        setup.fields[3]=dealer::bays[i-6];
        setup.fields[5]=200+i;
        setup.fields[8]=300+i;
        setup.fields[9]=i==6?storedStatus:0x20;
        setup.fields[10]=property;
        setup.fields[11]=i==6?repairFlag:uint32_t(changed);
        return put(setup);
    }
    return false;
}

vise_status_t bankNative(void*,U native,vise_native_ctx_v1* a){
    a->return_count=1;
    if(native==0x564953454F424A31ULL){
        assert(a->arg_count==2&&a->args[1]==6000);
        lastMessage=reinterpret_cast<const char*>(a->args[0]);
        ++objectives;a->returns[0]=!occupied;
    }
    else if(native==bank::balanceId)a->returns[0]=balanceAvailable?unsigned(balance):UINT64_MAX;
    else if(native==0x56495345424B524DULL)a->returns[0]=30000;
    else if(native==0x56495345424B4352ULL){
        assert(a->arg_count==1&&(a->args[0]==27650||a->args[0]==250));
        a->returns[0]=a->args[0];++credits;
        if(!creditDelayed)balance+=int(a->args[0]);
    }else if(native==0x56495345424B4442ULL){
        assert(a->arg_count==1&&a->args[0]==39500);
        a->returns[0]=a->args[0];++debits;
        balance-=int(a->args[0]);
    }else assert(false);
    return VISE_OK;
}

struct Case {
    fleet::Roster roster;
    fleet::Vehicle car;
    titles::Record receipt;
};

Case resetCase(){
    target=true;changed=false;hasCargo=false;hideCargo=false;loaded=false;
    rejectRemoval=false;creditDelayed=false;validStock=true;repairFlag=0;storedStatus=0x20;
    balance=70000;elapsed=1;removals=credits=debits=0;
    switchingDriver=switchedDriver=otherInventory=false;balanceAvailable=true;
    storedDamage=false;recent={};
    for(auto& handle:delivery::handles)handle=1;
    session::applied=++session::epoch;
    session::handle=1;session::readable=true;session::saveError=false;session::saved={};
    buyback.reset();
    Case out;
    assert(dealer::currentInventory(out.roster)&&out.roster.ready()&&out.roster.size==2);
    out.car=*out.roster.find(guid(6));
    out.receipt=titles::identity(out.car,39500);
    assert(session::change(out.receipt,true,session::epoch.load()));
    return out;
}

const char* advance(double delay=.3){elapsed+=delay;return buyback.poll();}
}

}

int main(){
    {
        fleet::Vehicle car{};car.inventory=0xc0000003u;
        car.row.guid.words[0]=car.row.parent.words[0]=0x80000000u;
        car.row.parent.words[3]=45;car.row.guid.words[3]=54;
        car.setup.fields[5]=341;car.setup.fields[8]=17;
        for(auto restored:dealer::restored){
            car.row.item=restored.base;car.setup.fields[12]=restored.preset;
            assert(dealer::restoration(car));
            for(auto other:dealer::restored)if(other.base!=restored.base){
                car.setup.fields[12]=other.preset;assert(!dealer::restoration(car));
            }
            car.setup.fields[12]=0;assert(!dealer::restoration(car));
            car.setup.fields[12]=restored.preset;car.setup.fields[8]=0;
            assert(!dealer::restoration(car));car.setup.fields[8]=17;
        }
    }
    using namespace buybackTest;
    api=&host;host.title_base=image;host.memory.read=memory;host.natives.invoke=native;
    host.log=[](uintptr_t,pengvin_log_level_t,pengvin_utf8_t){};perf.api=&host;
    host.natives.on_script_thread=[](){return true;};
    vise.invoke_native=bankNative;
    bank::bridge.store(&vise);bank::inDispatch=true;

    auto c=resetCase();
    // No notice while browsing, on save changes or after the first visible notice.
    // Protect a story objective and fall back to one host notification.
    host.phone.state=[](uintptr_t,pengvin_phone_state_t* phone){
        phone->flags=onPhone?PENGVIN_PHONE_STATE_HOME:0;return true;
    };
    host.toast=[](uintptr_t,pengvin_utf8_t line,uint32_t){
        ++toasts;assert(line.len&&line.len==std::strlen(lastMessage));
    };
    host.config.get_bool=[](uintptr_t,pengvin_config_id_t){return true;};
    market::available=true;
    auto& account=market::account;
    account.pending=carma::Milestone::halfway;account.noticeEpoch=session::epoch.load();
    onPhone=true;account.settle();assert(!objectives);
    onPhone=false;elapsed+=1;account.settle();account.settle();
    assert(objectives==1&&!toasts&&std::strstr(lastMessage,"500,000"));
    occupied=true;account.pending=carma::Milestone::premium;account.settle();account.settle();
    assert(objectives==2&&toasts==1&&std::strstr(lastMessage,"15%"));
    account.pending=carma::Milestone::premium;account.noticeEpoch--;account.settle();
    assert(objectives==2&&toasts==1&&account.pending==carma::Milestone::none);
    account.enqueue(carma::Milestone::halfway,session::epoch.load());
    account.enqueue(carma::Milestone::premium,session::epoch.load());
    const auto readPhone=host.phone.state;
    host.phone.state=[](uintptr_t,pengvin_phone_state_t*){return false;};
    elapsed+=1;account.settle();assert(objectives==2);
    host.phone.state=readPhone;occupied=false;elapsed+=1;account.settle();account.settle();
    assert(objectives==3&&std::strstr(lastMessage,"500,000"));
    elapsed+=7;account.settle();account.settle();
    assert(objectives==4&&std::strstr(lastMessage,"15%"));
    market::available=false;
    int price=0;
    auto quote=[&](){return buyback.quote(c.roster,c.car,c.receipt,price);};
    auto start=[&](){return buyback.start(c.roster,c.car,c.receipt,27650,70000);};
    assert(!quote()&&price==27650);
    assert(!buyback.start(c.roster,c.car,c.receipt,27651,70000)&&!removals&&!credits);
    auto bad=c.receipt;bad.paid++;
    assert(buyback.quote(c.roster,c.car,bad,price)&&!price);
    assert(start()&&buyback.busy()&&removals==1&&!credits);
    assert(!start()&&removals==1);
    assert(!advance()&&!credits);
    assert(!advance()&&credits==1&&balance==97650);
    assert(advance()&&!buyback.busy()&&removals==1&&credits==1);
    assert(session::saved.index(c.receipt)==-1&&!advance());

    c=resetCase();
    loaded=true;
    assert(quote()&&!price&&!start()&&!removals);
    loaded=false;
    hasCargo=true;
    assert(std::string_view(quote())=="Empty the trunk before returning this vehicle."&&!start());
    hideCargo=true;
    assert(!quote()&&price==27650);
    hasCargo=false;
    validStock=false;
    assert(quote()&&!start());
    validStock=true;
    changed=true;
    assert(!start()&&!removals);
    c=resetCase();
    assert(start()&&!advance());
    changed=true;
    assert(!advance()&&!credits);
    assert(advance(20)&&!start()&&removals==1&&!credits);

    c=resetCase();
    assert(start());
    ++balance;
    assert(!advance()&&advance()&&!credits&&!start());
    c=resetCase();
    rejectRemoval=true;
    assert(!start()&&buyback.busy()&&advance()&&!buyback.busy()&&!start()&&removals==1);
    c=resetCase();
    creditDelayed=true;
    assert(start()&&!advance()&&!advance()&&credits==1);
    assert(advance(7)&&!start()&&credits==1);
    c=resetCase();
    assert(start());
    buyback.reset();
    assert(!buyback.busy()&&!start()&&removals==1&&!credits);

    c=resetCase();
    assert(start()&&!target);
    switchingDriver=true;
    assert(!advance()&&buyback.busy()&&!credits);
    switchingDriver=false;switchedDriver=true;otherInventory=true;
    assert(!advance()&&buyback.busy()&&!credits);
    otherInventory=false;
    assert(!advance()&&!credits);
    assert(!advance()&&credits==1);
    balanceAvailable=false;
    assert(!advance()&&credits==1);
    balanceAvailable=true;changed=true;
    assert(!advance()&&credits==1&&session::saved.index(c.receipt)>=0);
    changed=false;
    assert(advance()&&!buyback.busy()&&removals==1&&credits==1);
    assert(session::saved.index(c.receipt)<0&&session::saved.history.spend==39500);

    c=resetCase();
    session::saved={};
    dealer::Order order;
    order.stage=dealer::Order::Fitting;order.until=elapsed+10;
    order.epoch=session::epoch.load();order.player=player;order.before=c.roster;
    order.before.cars[0]=*c.roster.find(guid(7));order.before.size=1;
    order.bay={c.car.row.parent,c.car.property,c.car.row.slot,1};
    order.car=dealer::listing(registry::bySpec(c.car.row.item)->model);
    order.newId=c.car.row.guid;order.spec=c.car.row.item;
    order.serial=c.car.setup.serial();order.key=c.car.setup.key();
    order.balance=70000;order.total=39500;
    balanceAvailable=false;
    assert(!order.poll(true)&&order.busy()&&!debits);
    balanceAvailable=true;
    assert(!order.poll(true)&&order.stage==dealer::Order::Debit&&debits==1&&balance==30500);
    switchingDriver=true;
    assert(!order.poll(false)&&order.busy()&&debits==1);
    switchingDriver=false;switchedDriver=true;otherInventory=true;
    assert(!order.poll(false)&&order.busy()&&debits==1);
    otherInventory=false;balanceAvailable=false;
    assert(!order.poll(false)&&order.busy()&&debits==1);
    balanceAvailable=true;changed=true;
    assert(!order.poll(false)&&session::saved.index(c.receipt)<0&&debits==1);
    changed=false;session::saveError=true;
    assert(order.poll(false)&&!order.busy()&&debits==1&&session::saved.index(c.receipt)>=0);
    assert(!order.poll(false)&&debits==1&&session::saved.history.spend==39500);

    host.toast=nullptr;
    for(bool scrap:{false,true}){
        c=resetCase();
        const auto neighbor=titles::identity(*c.roster.find(guid(7)),12345);
        assert(session::change(neighbor,true,session::epoch.load()));
        registry::Registry sale;
        sale.original=c.roster;sale.car=c.car;sale.character=player;sale.generation=session::applied;
        sale.scrap=scrap;sale.salePrice=scrap?0:27650;sale.sent=true;sale.expires=elapsed+12;
        target=false;
        sale.poll();elapsed+=.3;sale.poll();
        assert(sale.creditPending&&session::saved.index(c.receipt)>=0);
        sale.bankTick();elapsed+=.3;sale.bankTick();
        assert(balance==70000+(scrap?250:27650)&&credits==1);
        assert(session::saved.index(c.receipt)<0&&session::saved.index(neighbor)>=0&&
               session::saved.history.spend==51845);
    }

    std::cout<<"Carma settlement recovery, exact shop and scrap receipt retirement, and refusal checks passed\n";
}
