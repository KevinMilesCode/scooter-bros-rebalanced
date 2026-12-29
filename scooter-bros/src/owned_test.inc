{
    using namespace fleet;
    struct InventoryTest {
        bool duplicate=false,broken=false;
        Guid guid(unsigned i)const{return {{0x80000000,0,0,i}};}
        Search::Step child(Word,Guid parent,unsigned i,Row& row){
            unsigned n=parent.words[3];
            if(n>5||i>1||(i&&n!=5))return Search::Step::end;
            Word items[]={0,0xf773fc77u,0xd6b5e984u,0x7bcb4abau,0x46e1135fu,0x893f984bu};
            Word slots[]={0,0x7802a00fu,0xe99f1e83u,0x8d67a626u,0x48c26615u,0x2255fa35u};
            row={guid(n+1+i),items[n],broken?guid(999):parent,i?0x1142580eu:slots[n]};
            return Search::Step::row;
        }
        bool setup(Word,Guid key,Setup& d){
            bool target=duplicate||key.words[3]==7;
            d.fields[3]=key.words[3]==7?0x1142580e:0x2255fa35;
            d.fields[10]=0xd6b5e984;
            d.fields[5]=target?8:11;d.fields[8]=target?9:12;d.fields[12]=321;
            return true;
        }
    } inv;
    Search scan;
    scooter::Identity id{0x01A1AE9AB2380F78ULL,8,321,9};
    auto begin=[&](){assert(scan.start(123,inv.guid(1),id));};
    begin();scan.advance(inv,123,4);assert(scan.ongoing()&&!scan.unique());
    scan.advance(inv,123,40);assert(scan.unique()&&scan.result.site==Site::impound);
    assert(scan.result.row.guid==inv.guid(7));
    assert(!scan.ticket.valid(id)); // Matching impound GUID is never deliverable.
    assert(scan.result.validPlace()&&scan.roster.ready()&&scan.roster.size==2);
    Vehicle special=scan.result;
    scooter::Identity selected{0x10b562dec1e138aaULL,808u,123u,709u};
    special.row.item=0x8c1c772f;special.setup.fields[5]=selected.serial;
    special.setup.fields[8]=selected.saveKey;special.setup.fields[12]=0x8ef66517;
    assert(special.matches(selected));
    Vehicle edited=special;edited.setup.fields[12]++;
    assert(!edited.same(special)&&edited.matches(selected));
    edited.setup.fields[8]++;assert(!edited.matches(selected));
    edited=special;edited.setup.fields[5]++;assert(!edited.matches(selected));
    edited=special;edited.row.item++;assert(!edited.matches(selected));
    puts("PASS  original preset mismatch, exact identity and changed snapshot rejected");
    // Exercise the snapshot independently of the native phone row count.
    {
        auto full=scan.roster;
        auto car=full.cars[0];
        auto append=[&](unsigned i){
            car.row.guid=inv.guid(i);
            car.setup.fields[5]=i;car.setup.fields[8]=i+1000;
            car.row.slot=i;
            full.add(car);
        };
        for(unsigned i=0;i<Roster::limit-2;++i)append(100+i);
        assert(full.ready()&&full.size==Roster::limit);
        append(100+Roster::limit);
        assert(full.partial&&!full.ready()&&full.size==Roster::limit&&!full.consistent(full));
        puts("PASS  full ownership snapshot accepted, one extra vehicle blocks partial roster use");
    }
    auto before=scan.roster;
    auto after=before;
    assert(before.consistent(after));std::swap(after.cars[0],after.cars[1]);
    assert(before.consistent(after));
    after=before;after.size=1;
    assert(!before.consistent(after)&&before.consistent(after,&scan.result));
    assert(!before.consistent(after,&before.cars[0]));
    after.cars[0].row.slot++;
    assert(!before.consistent(after,&scan.result));
    after=before;after.size=1;after.partial=true;assert(!before.consistent(after,&scan.result));
    after=before;after.size=1;after.parents[0]=inv.guid(666);assert(!before.consistent(after,&scan.result));
    after=before;after.size=1;after.owner++;assert(!before.consistent(after,&scan.result));
    after=before;after.size=1;
    auto last=after;last.size=0;
    assert(after.consistent(last,&after.cars[0]));
    auto conflict=before.cars[1];conflict.row.item++;conflict.setup.fields[5]++;
    conflict.row.guid=inv.guid(50);conflict.row.slot++;
    after=before;after.add(conflict);assert(!after.ready());
    conflict.setup.fields[8]++;conflict.row.slot=before.cars[0].row.slot;
    after=before;after.add(conflict);assert(!after.ready());
    struct Contents {
        unsigned mode=0;
        Search::Step child(Word,Guid parent,unsigned i,Row& row){
            if(mode==3)return Search::Step::error;
            if(i>0)return Search::Step::end;
            if(parent.words[3]==7){
                row={{{0x80000000,0,0,12}},mode==2?1u:0x53511513u,parent,0x23c538be};
                return Search::Step::row;
            }
            assert(parent.words[3]==12);
            if(mode==1){
                row={{{0x80000000,0,0,13}},123,parent,1};
                return Search::Step::row;
            }
            return Search::Step::end;
        }
    } contents;
    StorageCheck trunk;
    for(unsigned m=0;m<4;++m){
        contents.mode=m;
        trunk.start(scan.result);trunk.advance(contents,123,1);trunk.advance(contents,123,1);
        assert(trunk.done&&trunk.state==(m==0?Cargo::empty:m==1?Cargo::occupied:Cargo::unknown));
    }
    trunk.start(scan.result);trunk.advance(contents,222,1);assert(trunk.done&&trunk.state==Cargo::unknown);
    puts("PASS  verified freed slot, last car, retained neighbors, missing parent, duplicate key across models, full and unreadable trunks");
    auto changed=scan.result;
    assert(scan.result.same(changed));changed.row.slot++;assert(!scan.result.same(changed));
    begin();scan.advance(inv,124,1);assert(scan.failed&&!scan.unique());
    inv.duplicate=true;begin();scan.advance(inv,123,40);assert(scan.failed&&!scan.unique());
    inv.broken=true;begin();scan.advance(inv,123,40);assert(scan.failed&&!scan.unique());
    assert(classify(0,0xd6b5e984,0xbad2e902)==Site::unresolved);
    assert(classify(0,0x1000,0xf773fc77)==Site::unresolved);
    assert(classify(0xab5bbf65,0,0)==Site::edition);
    assert(classify(0,0x1000,0xbad2e902)==Site::garage);
    puts("PASS  two cars of same model, unique impound identity, stale slot, mismatched parent, owner switch, duplicate rejection");
}
