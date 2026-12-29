#pragma once
namespace fleet {
// Bounded, in-memory snapshot of storage and all its vehicle rows. A missing
// or ambiguous row makes the entire snapshot unusable for a disposition.
struct Roster {
    static constexpr unsigned limit=96;
    Guid root{};
    Word owner=0;
    Vehicle cars[limit]{};
    Guid parents[limit]{};
    struct Location {Word container=0,property=0,collection=0,kind=0;};
    Location locations[limit]{};
    unsigned size=0,parentCount=0;
    bool complete=false,partial=false;
    bool ready()const{return complete&&!partial&&root.valid()&&owner&&owner!=UINT32_MAX&&parentCount;}
    bool hasParent(Guid id)const{
        for(unsigned i=0;i<parentCount;i++)if(parents[i]==id)return true;
        return false;
    }
    void addParent(Guid id,Word container=0,Word property=0,Word collection=0,Word kind=0){
        if(!id.valid()||parentCount==limit||hasParent(id)){partial=true;return;}
        locations[parentCount]={container,property,collection,kind};
        parents[parentCount++]=id;
    }
    const Vehicle* find(Guid id)const{
        for(unsigned i=0;i<size;i++)if(cars[i].row.guid==id)return cars+i;
        return nullptr;
    }
    void add(const Vehicle& v){
        if(size==limit||v.inventory!=owner||!v.row.item||!v.row.guid.valid()||!hasParent(v.row.parent)||
           v.site==Site::unresolved){partial=true;return;}
        for(unsigned i=0;i<size;i++){
            const auto& x=cars[i];
            if(x.row.guid==v.row.guid||
               (v.setup.serial()&&v.setup.serial()!=UINT32_MAX&&x.setup.serial()==v.setup.serial())||
               (v.setup.key()&&v.setup.key()!=UINT32_MAX&&x.setup.key()==v.setup.key())||
               ((v.site==Site::garage||v.site==Site::impound)&&x.row.parent==v.row.parent&&x.row.slot==v.row.slot)){
                partial=true;return;
            }
        }
        cars[size++]=v;
    }
    bool consistent(const Roster& later,const Vehicle* removed=nullptr)const{
        if(!ready()||!later.ready()||owner!=later.owner||!(root==later.root)||
           parentCount!=later.parentCount||size!=later.size+(removed?1u:0u))return false;
        for(unsigned i=0;i<parentCount;i++)if(!later.hasParent(parents[i]))return false;
        bool skipped=false;
        for(unsigned i=0;i<size;i++){
            const Vehicle& v=cars[i];
            const Vehicle* next=later.find(v.row.guid);
            if(removed&&v.same(*removed)){
                if(next||skipped||!later.hasParent(v.row.parent))return false;
                skipped=true;
                continue;
            }
            if(!next||!v.same(*next))return false;
        }
        return skipped==(removed!=nullptr);
    }
};

enum class Cargo {unknown,empty,occupied};
constexpr bool knownTrunk(Word item){
    return item==0x37055c7c||item==0x53511513||item==0xd9f82267||item==0xc6986959||item==0x700fbc49;
}
// Do not enumerate or log the contents. One child is enough to require
// emptying storage before a sale.
struct StorageCheck {
    Vehicle car{};
    Guid trunk{};
    unsigned cursor=0;
    bool done=false;
    Cargo state=Cargo::unknown;
    void start(const Vehicle& target){
        *this={};car=target;
        done=!target.row.guid.valid()||!target.inventory||target.inventory==UINT32_MAX;
    }
    template<class Reader> void advance(Reader& source,Word owner,unsigned budget=4){
        if(done)return;
        if(owner!=car.inventory){done=true;return;}
        while(budget--&&!done){
            Row row{};
            if(cursor>=96){done=true;return;}
            auto step=source.child(owner,car.row.guid,cursor++,row);
            if(step==decltype(step)::error){done=true;return;}
            if(step==decltype(step)::end){
                done=true;
                if(!trunk.valid())return;
                Row child{};
                auto data=source.child(owner,trunk,0,child);
                if(data==decltype(data)::end)state=Cargo::empty;
                if(data==decltype(data)::row&&child.guid.valid()&&child.parent==trunk)state=Cargo::occupied;
                return;
            }
            if(!(row.parent==car.row.guid)||!row.guid.valid()||row.guid==car.row.guid){done=true;return;}
            if(row.slot!=0x23c538be)continue;
            if(trunk.valid()){done=true;return;}
            if(!knownTrunk(row.item)){done=true;return;}
            trunk=row.guid;
        }
    }
};
}
