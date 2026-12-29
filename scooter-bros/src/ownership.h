#pragma once

// The title supplies a GUID for each inventory row. A model number or a
// vehicle's position in the list cannot identify an individual owned vehicle.
namespace fleet {
using Word=uint32_t;
struct Guid {
    Word words[4]{};
    bool valid()const{return words[0]==0x80000000&&(words[1]||words[2]||words[3]);}
    bool operator==(const Guid& x)const{return !std::memcmp(words,x.words,sizeof words);}
};
static_assert(sizeof(Guid)==16);
struct Row {
    Guid guid;
    Word item;
    Guid parent;
    Word slot;
};
static_assert(sizeof(Row)==40&&offsetof(Row,slot)==36);
struct Setup {
    Word fields[15];
    Word serial()const{return fields[5];}
    Word nameFirst()const{return fields[6];}
    Word nameSecond()const{return fields[7];}
    Word key()const{return fields[8];}
    Word parking()const{return fields[3];}
    Word property()const{return fields[10];}
    Word preset()const{return fields[12];}
    Word repair()const{return fields[11];}
};
static_assert(sizeof(Setup)==60);
enum class Site {unresolved,personal,pool,edition,garage,impound};
struct Vehicle {
    Word inventory{};
    Row row{};
    Setup setup{};
    Site site{};
    Word property=0,container=0;
    // The parent identifies the location. The cached spot must agree before disposal.
    bool validPlace() const {
        if(site==Site::garage||site==Site::impound)
            return property&&property==setup.property()&&row.slot&&row.slot==setup.parking();
        return site==Site::personal||site==Site::pool||site==Site::edition;
    }
    // 1.0.2.1 reported 20 on the stored Tulip and 70 on the edition
    // Buggy. Status is a separate guard, not proof of physical absence.
    bool storedForRelease() const {
        if(!validPlace())return false;
        switch(setup.fields[9]){
            case 0x20:return site==Site::garage||site==Site::impound;
            case 0x60:return true;
            case 0x70:return site==Site::edition||site==Site::garage||site==Site::impound;
            default:return false;
        }
    }
    bool ordinaryGarage() const {
        return site==Site::garage&&validPlace()&&property!=0x6b73f22b&&property!=0xa5e222d4;
    }
    // On the live Dominator Buggy, the original inventory preset differs
    // from the app variant despite identical model, serial and save key.
    // Keep the preset in same() for review-time changes, not as an ID.
    bool matches(scooter::Identity id)const{
        const auto* spec=catalog(id.model);
        return inventory&&inventory!=UINT32_MAX&&row.guid.valid()&&row.parent.valid()&&
            id.valid()&&spec&&row.item==spec->spec&&setup.key()==id.saveKey&&
            setup.serial()==id.serial;
    }
    bool same(const Vehicle& x)const{
        return inventory==x.inventory&&site==x.site&&property==x.property&&container==x.container&&row.guid==x.row.guid&&row.parent==x.row.parent&&
            row.slot==x.row.slot&&row.item==x.row.item&&
            !std::memcmp(setup.fields,x.setup.fields,sizeof setup.fields);
    }
};
constexpr bool cityLot(Word id){
    switch(id){
        case 0xd6b5e984:case 0xa59cc17f:case 0xe1c83441:case 0x5cb1c6eb:
        case 0x5c495342:case 0xbaaae931:case 0x0190d798:case 0xeb56e815:
        case 0x93e591d7:case 0x007845b8:case 0xdf585731:return true;
        default:return false;
    }
}
constexpr Site classify(Word parent,Word property,Word collection){
    if(parent==0x9d966c16)return Site::personal;
    if(parent==0xd74179c5)return Site::pool;
    if(parent==0xab5bbf65)return Site::edition;
    if(collection==0xf773fc77&&cityLot(property))return Site::impound;
    if(collection==0xbad2e902&&property&&!cityLot(property))return Site::garage;
    return Site::unresolved;
}
}

#include "roster.h"
namespace fleet {
// Reads are bounded per tick and scoped to the identity on the service page.
// The same model can exist in multiple properties and with different presets.
struct Search {
    struct Path {
        Guid guid{};
        Word item=0,property=0,collection=0;
        unsigned next=0;
        bool vehicles=false;
        Word slot=0;
    };
    Path stack[7]{};
    enum class Step {end,row,error};
    // Keep only the selected registration path, never an inventory
    // pointer. Re-read that exact path at Request, even for a $0 repair.
    struct Ticket {
        Vehicle car{};
        Guid root{};
        Path chain[7]{};
        unsigned count=0;
        bool valid(scooter::Identity selected)const{
            return count&&count<=7&&root.valid()&&car.matches(selected)&&car.validPlace()&&
                car.site!=Site::unresolved&&car.site!=Site::impound;
        }
        template<class Source> bool current(Source& source,scooter::Identity id)const{
            if(!valid(id)||source.current()!=car.inventory||!(source.root(car.inventory)==root))return false;
            Guid parent=root;
            for(unsigned i=0;i<count;++i){
                const auto& expected=chain[i];
                Row row{};
                if(!expected.next||!(parent==expected.guid)||
                   source.child(car.inventory,parent,expected.next-1,row)!=Step::row||
                   !(row.parent==parent)||!row.guid.valid())return false;
                if(i+1==count){
                    if(!(row.guid==car.row.guid)||!(row.parent==car.row.parent)||
                       row.item!=car.row.item||row.slot!=car.row.slot)return false;
                }else if(!(row.guid==chain[i+1].guid)||row.item!=chain[i+1].item||
                          row.slot!=chain[i+1].slot)return false;
                parent=row.guid;
            }
            Setup actual{};
            return source.setup(car.inventory,car.row.guid,actual)&&
                !std::memcmp(&actual,&car.setup,sizeof actual);
        }
    } ticket{};
    Guid visited[384]{};
    unsigned depth=0,seen=0,found=0;
    Word owner=0;
    scooter::Identity selection{};
    Vehicle result{};
    Roster roster{};
    bool finished=false,failed=false;
    const char* reason="ok";
    unsigned comparisons=0,matchBits=0;
    void fail(const char* cause){failed=true;reason=cause;roster.complete=false;}
    bool ongoing()const{return depth&&!finished&&!failed;}
    bool unique()const{return finished&&!failed&&found==1&&result.matches(selection);}
    bool seenBefore(const Guid& guid){
        if(!guid.valid()||seen>=384)return true;
        for(unsigned i=0;i<seen;++i)if(visited[i]==guid)return true;
        visited[seen++]=guid;
        return false;
    }
    bool start(Word inventory,Guid root,scooter::Identity selected){
        *this={};selection=selected;owner=inventory;
        if(!selected.valid()||!inventory||inventory==UINT32_MAX||seenBefore(root)||!catalog(selected.model)){
            fail("invalid_root");return false;
        }
        roster.root=root;roster.owner=inventory;
        stack[depth++]={root,0x48c58e62};return true;
    }
    bool startAll(Word inventory,Guid root){
        *this={};owner=inventory;
        if(!inventory||inventory==UINT32_MAX||seenBefore(root)){fail("invalid_root");return false;}
        roster.owner=owner;roster.root=root;
        stack[depth++]={root,0x48c58e62};return true;
    }
    template<class Reader> void advance(Reader& source,Word current,unsigned budget=12){
        if(current!=owner){fail("owner_changed");return;}
        while(ongoing()&&budget--){
            auto& node=stack[depth-1];
            Row row{};
            if(node.next>96){fail("child_limit");return;}
            auto read=source.child(owner,node.guid,node.next++,row);
            if(read==Step::error){fail("child_read");return;}
            if(read==Step::end){
                if(!--depth){finished=true;roster.complete=true;}
                continue;
            }
            if(!(row.parent==node.guid)||seenBefore(row.guid)){fail("parent_or_cycle");return;}
            if(node.vehicles){
                Vehicle car{owner,row,{},classify(node.item,node.property,node.collection),node.property,node.item};
                if(!source.setup(owner,row.guid,car.setup)){
                    roster.partial=true;
                    if(selection.valid()&&row.item==catalog(selection.model)->spec){fail("setup_read");return;}
                    continue;
                }
                roster.add(car);
                if(!selection.valid())continue;
                if(row.item!=catalog(selection.model)->spec){
                    if(car.setup.key()==selection.saveKey||car.setup.serial()==selection.serial){
                        fail("shared_id");return;
                    }
                    continue;
                }
                ++comparisons;
                matchBits|=(car.setup.serial()==selection.serial?1:0)|(car.setup.key()==selection.saveKey?2:0)
                   |(car.setup.preset()==selection.variant?4:0)|(car.setup.preset()==0?8:0)
                   |(car.setup.key()==selection.serial?16:0)|(car.setup.serial()==selection.saveKey?32:0);
                if(car.setup.serial()!=selection.serial&&car.setup.key()!=selection.saveKey)continue;
                if(!car.matches(selection)){fail("identity");return;}
                if(++found!=1){fail("duplicate");return;}
                result=car;
                ticket.car=car;ticket.root=roster.root;ticket.count=depth;
                for(unsigned j=0;j<depth;++j)ticket.chain[j]=stack[j];
                continue;
            }
            Path next{row.guid,row.item,node.property,node.collection};
            next.slot=row.slot;
            if(depth==1){
                if(row.item==0xf773fc77||row.item==0xbad2e902)next.collection=row.item;
                else if(row.item==0xab5bbf65)next.vehicles=true;
                else if(row.item!=0x87c367a9)continue;
            }else if(node.item==0x87c367a9){
                if(row.item!=0x9d966c16&&row.item!=0xd74179c5&&row.item!=0xab5bbf65)continue;
                next.vehicles=true;
            }else if(depth==2&&node.collection){
                if(row.slot!=0xe99f1e83)continue;
                next.property=row.item;
            }else if(depth==3){
                if(row.slot!=0x8d67a626&&row.slot!=0xbbaa729f)continue;
            }else if(depth==4&&row.slot==0x48c26615)next.vehicles=true;
            else continue;
            if(next.vehicles)roster.addParent(next.guid,next.item,next.property,next.collection,node.slot);
            stack[depth++]=next;
        }
    }
};
}
