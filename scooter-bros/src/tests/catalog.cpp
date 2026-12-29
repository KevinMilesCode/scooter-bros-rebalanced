#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <set>
#include <string_view>

using U=uint64_t;
#include "../catalog.h"
#include "../dealer_catalog.h"
#include "../dealer_specs.h"
#include "../dealer_options.h"

namespace {
using std::string_view;

struct Group {
    string_view category,section;
    bool operator==(const Group& other)const{
        return category==other.category&&section==other.section;
    }
};

constexpr Group groups[]={
    {"Compacts","City"},
    {"Coupes","Classic"},{"Coupes","Luxury"},{"Coupes","Sport"},
    {"Motorcycles","Cruisers"},{"Motorcycles","Dirt and Dual-Sport"},
    {"Motorcycles","Scooters"},{"Motorcycles","Street and Sport"},
    {"Muscle","Classic"},{"Muscle","Modern"},
    {"Pickups","Classic"},{"Pickups","Heavy Duty"},{"Pickups","Standard"},
    {"Sedans","Classic"},{"Sedans","Luxury"},{"Sedans","Sport"},{"Sedans","Standard"},
    {"Sports Cars","Classic"},{"Sports Cars","Modern"},
    {"Supercars","Classic"},{"Supercars","Modern"},
    {"SUVs","Luxury"},{"SUVs","Off-Road"},{"SUVs","Standard"},
    {"Vans","Cargo"},{"Vans","Passenger"},
};

void verifyStock(){
    static_assert(std::size(dealer::stock)==154);
    std::set<U> modelIds;
    std::set<uint32_t> specItems;
    std::size_t group=0;
    int previousPrice=0;
    for(const auto& entry:dealer::stock){
        assert(entry.category&&entry.section);
        const Group current{entry.category,entry.section};
        if(!(current==groups[group])){
            ++group;
            assert(group<std::size(groups)&&current==groups[group]);
            previousPrice=0;
        }
        assert(entry.total()<=2000000&&entry.total()<=entry.price);
        assert(entry.price>=1000&&entry.price<=10000000&&entry.price>=previousPrice);
        if(previousPrice){
            const auto* last=&entry-1;
            for(bool member:{true,false})assert(last->total(member)<=entry.total(member));
            if(previousPrice==entry.price)assert(std::string_view(catalog(last->model)->title)<catalog(entry.model)->title);
        }
        previousPrice=entry.price;
        assert(modelIds.insert(entry.model).second);
        assert(dealer::listing(entry.model)==&entry);
        const auto* model=catalog(entry.model);
        assert(model&&model->title&&*model->title&&model->spec&&model->spec!=UINT32_MAX);
        assert(specItems.insert(model->spec).second);
        assert(dealer::road(model->spec));
    }
    assert(group+1==std::size(groups));

    const auto* enduro=dealer::listing(0xC63881012176A9D4ULL);
    assert(enduro&&string_view(enduro->category)=="Motorcycles"&&enduro->price==9500);
    const auto* ragno=dealer::listing(0x5CC62112F58B4E42ULL);
    assert(ragno&&string_view(ragno->section)=="Scooters"&&ragno->price==8900);
    const auto* granger=dealer::listing(0x1226EFAFEE3CCE80ULL);
    assert(granger&&string_view(granger->category)=="SUVs"&&granger->price==25500);
    const auto* thrax=dealer::listing(0x98616824B640027AULL);
    assert(thrax&&string_view(thrax->category)=="Supercars"&&thrax->price==3000000&&thrax->total()==1950000);
    assert(granger->total(true)==21675&&thrax->total(true)==1950000);
    assert(dealer::specs[granger-dealer::stock].kit==0x1456e9c9u);
    assert(dealer::specs[3].kit==0xa547b790u&&dealer::specs[dealer::listing(0xBF0A70C52349C98FULL)-dealer::stock].kit==0x4f76927au);
    assert(dealer::specs[dealer::listing(0x7BC49229355A3150ULL)-dealer::stock].stow==0);
    // These have raw prices but standard shops reject their registrations.
    for(U blocked:{0xA3BA78A119B73731ULL,0xC38702A78B32861BULL,0x071F190F26C024CCULL,0xCECE28CC3ED61D3EULL})
        assert(catalog(blocked)&&!dealer::listing(blocked));
    assert(!dealer::listing(0));
}

void verifyRoadItems(){
    const auto* begin=std::begin(dealer::roadItems);
    const auto* end=std::end(dealer::roadItems);
    assert(std::is_sorted(begin,end)&&std::adjacent_find(begin,end)==end);
    for(const auto item:dealer::roadItems){
        assert(item&&item!=UINT32_MAX&&dealer::road(item));
        assert(std::any_of(std::begin(models),std::end(models),
                           [item](const ModelSpec& model){return model.spec==item;}));
    }

    constexpr U excluded[]={
        0x0AF5430C4343839EULL, // Blade 500 boat
        0xE8C66FF6F335D9C2ULL, // Clarion boat
        0xF9C61F0E90752BEDULL, // Mallard plane
        0x58FC7079F9A30ABAULL, // Police Maverick helicopter
        0x64C00B97DCD65192ULL, // Aphid bicycle
        0xB8A9409BD69C586CULL, // Scorcher bicycle
        0x833F7939ECB6A4E3ULL, // Rhino Tank
        0x0D9CA116D9C1B64AULL, // Metrotrain
        0x36A5593334CF0B3AULL, // Bale Trailer
    };
    for(const auto hash:excluded){
        const auto* model=catalog(hash);
        assert(model&&!dealer::listing(hash)&&!dealer::road(model->spec));
    }
    assert(!dealer::listing(0x036FE6FD0A3959A0ULL)&&dealer::road(0x2f6febe0u)); // Pulsebike
    assert(!dealer::road(0)&&!dealer::road(UINT32_MAX));
}

void verifyGarages(){
    constexpr struct {uint32_t id;string_view name;} purchased[]={
        {0x1d2920c4u,"Bonita Court Garage"},
        {0x25797657u,"Atlantic Court Garage"},
        {0x3ce76600u,"Mitchel Auto Center"},
        {0x4035403bu,"Vela Rota Drive Garage"},
        {0x4b6dc92fu,"Store n' Bolt"},
        {0x7223969au,"Wyatt Motors"},
        {0x846ae545u,"Persistence Road Garage"},
        {0xd11302f8u,"7th Avenue Garage"},
    };
    static_assert(std::size(purchased)==8);
    for(const auto& garage:purchased){
        const auto* name=dealer::garageName(garage.id);
        assert(name&&garage.name==name);
    }
    constexpr uint32_t excluded[]={
        0x03a8c82a,0x6a1e2fa5,0x72254fb4,0x82398b06,0xbb1c2bf6, // Story garages
        0x242f09fb,0xba1ca319,0x3bb3ec12,0x1d285cdb, // No verified sale
        0x54b80379,0x5f5294a6, // Unavailable
        0x3a65e599,0x6b73f22b,0xa5e222d4, // Edition garages
        0x01c675fb,0x2bfc1c7d,0x3bbf01dd,0x5c9c70e7,0x85e736e9, // Safehouses
        0xbaaae931,0x007845b8,0x93e591d7, // Impounds
        0,UINT32_MAX,
    };
    for(const auto id:excluded)assert(!dealer::garageName(id));
}
}

void verifySpecs(){
    std::set<unsigned> colors;
    for(const auto& f:dealer::finishes){
        assert(f.name&&*f.name&&colors.insert(f.item).second);
        assert((f.item==0)==(f.rgb==0));
    }
    assert(std::size(dealer::finishes)==10);
    for(unsigned i=0;i<std::size(dealer::stock);++i){
        const auto& spec=dealer::specs[i];
        assert(spec.seats>=1&&spec.seats<=6&&spec.pounds>=100);
        assert(!spec.stow||spec.stow==2||spec.stow==4||spec.stow==6||spec.stow==10);
        assert(spec.gears>=1&&spec.gears<=10&&spec.rpm>=2500);
        const auto& row=dealer::stock[i];
        if(string_view(row.category)=="Motorcycles")assert(!spec.stow);
        if(row.model==0x01A1AE9AB2380F78ULL)assert(spec.seats==2&&spec.stow==2);
        if(row.model==0xF6A2671DB763F034ULL)assert(spec.seats==4&&spec.stow==6);
        if(row.model==0xF1F7FF01F23FE089ULL)assert(spec.seats==2&&spec.stow==10);
    }
}

int main(){
    verifySpecs();
    verifyStock();
    verifyRoadItems();
    verifyGarages();
    std::puts("PASS  154 grouped dealership listings, road eligibility and eight purchased garages");
}
