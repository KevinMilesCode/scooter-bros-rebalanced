#include "pengvin_mod.h"
#include "invoice.h"
#include <atomic>
#include <chrono>
#include <iterator>
#include <memory>
#include <mutex>
#include <vector>

namespace portraits {
struct MockPicture {std::vector<uint32_t> bgra;int width=0,height=0;};
using Picture=std::shared_ptr<const MockPicture>;
struct {
    Picture get(uint64_t){return {};}
    void neighbors(const uint64_t*,unsigned){}
} cache;
}

namespace {
const pengvin_host_api_t* api=nullptr;
using U=uint64_t;
#include "catalog.h"
#include "showroom.h"
#include "dealer_catalog.h"
#include "dealer_ui.h"
}

static pengvin_phone_app_t app{};
static constexpr unsigned tile=81;
static unsigned adds=0,removes=0,paints=0,closes=0,prepares=0,uploads=0,draws=0,destroys=0;
static bool prepare(uintptr_t){++prepares;return true;}
static uint32_t add(uintptr_t,const pengvin_phone_app_t* a){++adds;app=*a;return tile;}
static bool remove(uintptr_t,uint32_t id){++removes;return id==tile;}
static bool close(uintptr_t,uint32_t id){++closes;app.on_closed(0,0);return id==tile;}
static bool paint(uintptr_t,uint32_t id,const uint8_t* data,size_t size){
    ++paints;
    return id==tile&&size==512u*1024*4&&data[3]==255;
}
static uint32_t canvas(uintptr_t,uint32_t w,uint32_t h){return w==1280&&h==720?4:0;}
static int32_t update(uintptr_t,uint32_t id,const uint8_t* data,size_t size,uint32_t stride){
    ++uploads;
    return (id==4||id==5)&&size==1280u*720*4&&stride==5120&&data[3]==255;
}
static int32_t draw(uintptr_t,uint32_t id,float,float,float w,float h,float,float,float,float alpha){
    ++draws;
    return (id==4||id==5)&&w>0&&h>0&&alpha>0;
}
static void destroy(uintptr_t,uint32_t){++destroys;}

int main(){
    for(auto& item:dealer::stock){
        auto receipt=dealer::includedTax(item.total());
        if(receipt.vehicle+receipt.state+receipt.county!=item.total()||receipt.vehicle<1||
           receipt.county>50||receipt.county<0||std::abs(100LL*receipt.state-6LL*receipt.vehicle)>100)return 40;
    }
    auto small=dealer::includedTax(1070),edge=dealer::includedTax(5350),large=dealer::includedTax(39500);
    if(small.state!=60||small.county!=10||edge.vehicle!=5000||edge.county!=50||
       large.vehicle!=37217||large.county!=50||large.state!=2233)return 41;
    pengvin_host_api_t h{};
    api=&h;
    if(dealerui::install())return 1;
    h.phone.prepare=prepare;h.phone.add=add;h.phone.remove=remove;h.phone.close=close;h.phone.paint=paint;
    if(!dealerui::install()||prepares!=1)return 2;
    dealerui::Info state{};
    dealerui::tick(state,false);
    if(adds)return 3;
    dealerui::tick(state,true);
    if(adds!=1||app.flags||app.icon_width!=128||!app.on_opened||dealerui::open())return 4;
    app.on_opened(0);
    if(!app.on_press(0,PENGVIN_PHONE_ACCEPT,false)||dealerui::tick(state,true).model||paints!=1)return 5;
    if(!dealerui::open()||dealerui::ui::scene.nav.page!=dealerui::ui::Page::types)return 6;
    pengvin_overlay_t drawTo{};
    drawTo.size=sizeof drawTo;drawTo.width=1680;drawTo.height=1050;
    drawTo.canvas_create=canvas;drawTo.canvas_update=update;drawTo.canvas_draw=draw;drawTo.canvas_destroy=destroy;
    {
        const auto past=dealerui::ui::Clock::now()-std::chrono::seconds(1);
        dealerui::ui::inputs.start=past;
        dealerui::ui::texture.start=past;
    }
    dealerui::overlay(0,&drawTo);
    if(uploads!=1||draws!=1)return 7;
    const auto key=[&](uint32_t code,bool repeat=false){
        app.on_press(0,code,repeat);
        const auto ret=dealerui::tick(state,true);
        dealerui::overlay(0,&drawTo);
        return ret;
    };
    const auto page=[](){return dealerui::ui::scene.nav.page;};
    using dealerui::ui::Page;
    if(key(PENGVIN_PHONE_ACCEPT,true).model||page()!=Page::types)return 8;
    if(key(PENGVIN_PHONE_ACCEPT).model||page()!=Page::vehicles)return 9;
    if(key(PENGVIN_PHONE_ACCEPT).model||page()!=Page::detail)return 10;
    if(key(PENGVIN_PHONE_ACCEPT).model||page()!=Page::detail)return 35;
    key(PENGVIN_PHONE_LEFT);
    if(dealerui::ui::scene.nav.finish!=std::size(dealer::finishes)-1)return 36;
    key(PENGVIN_PHONE_RIGHT);
    if(dealerui::ui::scene.nav.finish!=0)return 37;
    if(key(PENGVIN_PHONE_BACK).model||page()!=Page::vehicles)return 38;
    if(key(PENGVIN_PHONE_BACK).model||page()!=Page::types)return 11;
    const auto prior=uploads;
    dealerui::tick(state,true); dealerui::overlay(0,&drawTo);
    if(uploads!=prior)return 28;
    key(PENGVIN_PHONE_DOWN);
    key(PENGVIN_PHONE_ACCEPT);
    if(page()!=Page::sections)return 12;
    key(PENGVIN_PHONE_BACK);
    if(page()!=Page::types||dealerui::ui::scene.nav.type!=1)return 13;
    key(PENGVIN_PHONE_UP);
    key(PENGVIN_PHONE_ACCEPT);
    state.balance=50000;state.ready=true;state.garage=true;state.free=2;
    state.bays[0]={"Bonita Court Garage",2};state.bays[1]={"Other garage",1};
    state.revision=7;
    dealerui::tick(state,true);
    dealerui::overlay(0,&drawTo);
    key(PENGVIN_PHONE_ACCEPT);
    if(page()!=Page::detail)return 39;
    key(PENGVIN_PHONE_RIGHT);
    key(PENGVIN_PHONE_ACCEPT);
    if(page()!=Page::garages)return 14;
    key(PENGVIN_PHONE_DOWN);
    key(PENGVIN_PHONE_ACCEPT);
    if(page()!=Page::buy)return 15;
    key(PENGVIN_PHONE_UP);
    if(key(PENGVIN_PHONE_ACCEPT).model||page()!=Page::buy)return 29;
    key(PENGVIN_PHONE_DOWN);
    ++state.revision;
    if(key(PENGVIN_PHONE_ACCEPT).model||page()!=Page::buy)return 16;
    key(PENGVIN_PHONE_BACK);key(PENGVIN_PHONE_ACCEPT);
    const auto order=key(PENGVIN_PHONE_ACCEPT);
    if(!order.model||order.finish!=1||order.serial||order.bay!=1||order.price!=5500||order.revision!=8||page()!=Page::receipt)return 17;
    if(key(PENGVIN_PHONE_ACCEPT,true).model||key(PENGVIN_PHONE_ACCEPT).model)return 18;
    state.balance-=order.price;--state.free;
    auto receiptNow=[&](){return dealerui::ui::describe(dealerui::ui::scene.nav,state);};
    using Receipt=showroom::Receipt;
    if(receiptNow().receipt!=Receipt::checking)return 53;
    state.status="Order unconfirmed. Reload your earlier save before continuing.";
    if(receiptNow().receipt!=Receipt::attention||!receiptNow().alert)return 54;
    state.status="Parked. Pick up in person or request through Scooter Bros.";
    state.busy=true;
    key(PENGVIN_PHONE_BACK);
    if(!dealerui::open()||page()!=Page::receipt||receiptNow().receipt!=Receipt::checking)return 55;
    state.busy=false;
    if(receiptNow().receipt!=Receipt::paid||receiptNow().alert)return 56;
    key(PENGVIN_PHONE_DOWN);
    if(receiptNow().selected)return 57;
    auto dismissal=key(PENGVIN_PHONE_BACK);
    if(dismissal.model||dismissal.serial!=UINT32_MAX||page()!=Page::vehicles)return 19;
    state.status=nullptr;
    key(PENGVIN_PHONE_BACK);
    for(unsigned i=0;i<dealerui::ui::types().count;++i)key(PENGVIN_PHONE_DOWN);
    key(PENGVIN_PHONE_ACCEPT);
    if(page()!=Page::purchases)return 20;
    state.count=1;state.owned[0]={order.model,234,5500,3850,"Park this vehicle in your garage."};
    if(key(PENGVIN_PHONE_ACCEPT).model||page()!=Page::purchases)return 21;
    state.owned[0].reason=nullptr;
    dealerui::tick(state,true);
    dealerui::overlay(0,&drawTo);
    key(PENGVIN_PHONE_ACCEPT);
    if(page()!=Page::sell)return 22;
    const auto offer=key(PENGVIN_PHONE_ACCEPT);
    if(offer.model!=order.model||offer.serial!=234||offer.price!=3850||page()!=Page::receipt)return 23;
    state.balance+=offer.price;++state.free;state.count=0;
    state.status="Vehicle returned. Buyback paid to BuckMe.";
    if(receiptNow().receipt!=Receipt::credited||receiptNow().alert)return 58;
    dealerui::tick(state,true);
    dealerui::overlay(0,&drawTo);
    key(PENGVIN_PHONE_ACCEPT);
    key(PENGVIN_PHONE_BACK);
    if(page()!=Page::types||app.on_press(0,PENGVIN_PHONE_BACK,false))return 24;
    app.on_closed(0,0);
    dealerui::overlay(0,&drawTo);
    if(dealerui::open()||destroys!=1)return 25;
    app.on_opened(0);
    dealerui::reset();
    if(dealerui::open()||closes!=1)return 26;
    {
        using namespace dealerui;
        using namespace dealerui::transition;
        static unsigned clips=0,pops=0,created=0;
        drawTo.canvas_create=[](uintptr_t,uint32_t w,uint32_t h)->uint32_t{
            return w==1280&&h==720?4+created++:0;
        };
        drawTo.push_clip=[](uintptr_t,float,float,float,float){++clips;};
        drawTo.pop_clip=[](uintptr_t){++pops;};
        app.on_opened(0);
        ui::inputs.start=ui::Clock::now()-std::chrono::seconds(1);
        tick(state,true);overlay(0,&drawTo);
        key(PENGVIN_PHONE_DOWN);
        if(motion.blend!=Blend::gallery||!clips||clips!=pops)return 60;
        key(PENGVIN_PHONE_UP);
        key(PENGVIN_PHONE_ACCEPT);
        if(motion.blend!=Blend::page||page()!=Page::vehicles)return 61;
        key(PENGVIN_PHONE_DOWN);
        if(motion.blend!=Blend::photo||created!=2)return 62;
        auto before=uploads;
        motion.changed-=std::chrono::seconds(1);
        overlay(0,&drawTo);
        if(motion.blend!=Blend::none||before!=uploads||clips!=pops)return 63;
        key(PENGVIN_PHONE_ACCEPT);
        key(PENGVIN_PHONE_ACCEPT);
        key(PENGVIN_PHONE_ACCEPT);
        if(page()!=Page::buy||key(PENGVIN_PHONE_ACCEPT).model||page()!=Page::buy)return 64;
        motion.changed-=std::chrono::seconds(1);
        overlay(0,&drawTo);
        if(ui::inputs.shown.load()!=ui::inputs.stamp)return 65;
        app.on_closed(0,0);
        overlay(0,&drawTo);
        if(destroys!=3||created!=2||clips!=pops)return 66;
    }
    dealerui::tick(state,false);
    if(removes!=1)return 27;
    dealerui::ui::Navigation examples{};
    examples.page=Page::garages;
    state.free=3;
    state.bays[0]={"Persistence Road Garage",1};
    state.bays[1]={"Vela Rota Drive Garage",1};
    state.bays[2]={"Purchased Garage (4B6DC92F)",1};
    auto sample=dealerui::ui::describe(examples,state);
    if(std::strcmp(sample.labels[0],"Persistence Road")||
       std::strcmp(sample.labels[1],"Vela Rota Drive")||
       std::strcmp(sample.labels[2],"Garage 4B6DC92F"))return 30;
    state.status=nullptr;
    examples.accept(state);
    if(examples.page!=Page::buy||
       std::strcmp(examples.review.bayName,"Persistence Road Garage"))return 31;
    examples.page=Page::purchases;
    state.count=1;
    state.owned[0]={order.model,4013531840u,5500,3850,nullptr};
    if(dealerui::ui::describe(examples,state).values[0][0])return 32;
    state.count=2;
    state.owned[1]={order.model,4013521840u,5500,3850,nullptr};
    if(!dealerui::ui::earlierPurchase(state.owned[1],state.owned[0])||dealerui::ui::earlierPurchase(state.owned[0],state.owned[1]))return 67;
    sample=dealerui::ui::describe(examples,state);
    if(std::strcmp(sample.values[0],"Ref 1840-2")||
       std::strcmp(sample.values[1],"Ref 1840-1"))return 33;
    state.owned[0].parked={"Persistence Road Garage",2};
    examples.accept(state);
    if(examples.page!=Page::sell||std::strcmp(examples.review.vehicleRef,"Ref 1840-2"))return 34;
    std::swap(state.owned[0],state.owned[1]);
    examples.sync(state);
    sample=dealerui::ui::describe(examples,state);
    if(examples.record!=1||std::strcmp(sample.values[3],"Ref 1840-2")||
        !std::strstr(sample.category,"Persistence Road Garage  /  Bay 2"))return 68;
    state.owned[1].serial=145061839;
    state.owned[0].serial=144966846;
    if(!dealerui::ui::earlierPurchase(state.owned[1],state.owned[0]))return 69;
    // Exercise every type and section, both key legends and both ends
    // of a scrolled list without relying on local game art.
    {
        dealerui::ui::Navigation route;
        auto pixels=std::make_unique<uint32_t[]>(showroom::width*showroom::height);
        auto verifyView=[&](bool gallery){
            auto card=dealerui::ui::describe(route,state);
            auto view=card.view(nullptr);
            if(gallery&&(!view.features||view.features>3||view.groupSize<view.features||
                !std::strcmp(showroom::art::Page::pitch(view.category),showroom::art::strap)))return false;
            return showroom::render(view,pixels.get())&&pixels[0]>>24==255;
        };
        for(bool pad:{false,true})for(unsigned type=0;type<dealerui::ui::types().count;++type){
            route={};route.type=type;state.pad=pad;
            if(!verifyView(true))return 50;
            auto sections=route.sections();
            for(unsigned j=0;j<sections.count;++j){
                route.section=j;route.page=Page::sections;
                if(!verifyView(true))return 51;
                route.page=Page::vehicles;route.car=route.listing().size()-1;
                if(!verifyView(false))return 52;
                route.car=0;
            }
        }
        state.pad=false;
    }
    // The car can be viewed below the threshold, but never submitted.
    state.balance=4000000;state.garage=true;state.ready=true;
    for(const auto& item:dealer::stock){
        dealerui::ui::Navigation nav;
        for(unsigned i=0;i<dealerui::ui::types().count;++i){
            nav.type=i;
            const auto category=nav.category();
            if(&item<dealer::stock+category.from||&item>=dealer::stock+category.to)continue;
            const auto groups=nav.sections();
            for(unsigned j=0;j<groups.count;++j){
                nav.section=j;
                const auto range=nav.listing();
                if(&item<dealer::stock+range.from||&item>=dealer::stock+range.to)continue;
                nav.car=unsigned(&item-dealer::stock)-range.from;break;
            }
            break;
        }
        if(&nav.stock()!=&item)return 42;
        nav.page=Page::detail;
        state.history.spend=999999;
        if(bool(nav.buyBlock(state))!=bool(item.memberPrice))return 43;
        if(item.memberPrice){
            nav.accept(state);
            if(nav.page!=Page::detail||!dealerui::ui::describe(nav,state).alert)return 44;
        }
        state.history.spend=1000000;
        auto member=dealerui::ui::describe(nav,state);
        const int expected=item.memberPrice?item.memberPrice:(item.price*85+50)/100;
        if(member.price!=expected||member.original!=item.price||member.buyback!=(expected*7+5)/10)return 45;
        nav.accept(state);nav.accept(state);
        if(nav.page!=Page::buy||nav.review.action.price!=expected)return 46;
        state.history.spend=0;
        if(nav.accept(state).model)return 47;
        state.history.spend=1000000;
        if(nav.accept(state).price!=expected)return 48;
    }
    dealerui::shutdown();
    std::printf("Carma fake-host flow passed. %u texture uploads, %u draws\n",uploads,draws);
}
