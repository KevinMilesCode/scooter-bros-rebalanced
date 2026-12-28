using namespace stored;
void testPool(){
    constexpr Ptr base=0x10000000,rows=0x30000000,a=rows+256,b=rows+512,parts=rows+1024;
    Index index{8,2,rows};
    Ptr ids[]={a,b};
    State row{},other{};row.flags=row.kept=0xff;row.key=17;other.key=11;
    row.damage={1,2,parts};
    Block block{};
    std::memset(block.control,255,16);
    block.slot[5]={0x7570e9f7,12.5f};block.control[5]=0x77;
    block.slot[11]={0x1324c9da,3.6f};block.control[11]=0x5a;
    bool swapped=false;
    auto read=[&](Ptr address,void* dest,size_t bytes){
        auto copy=[&](const auto& x){if(sizeof x!=bytes)return false;std::memcpy(dest,&x,bytes);return true;};
        if(address==base+poolRva)return copy(index);
        if(address==rows)return copy(ids);
        if(address==a+16)return copy(row.key);
        if(address==b+16)return copy(other.key);
        if(address==a)return copy(row);
        if(address==parts){if(swapped)row.key=13;return copy(block);}
        return false;
    };
    Snapshot snap;
    auto lookupNow=[&]{return lookup(base,{255,17,300,29},read,snap);};
    assert(lookupNow()&&snap.match==Snapshot::serial&&snap.count==2&&*snap.shell()==12.5f);
    row.key=29;assert(lookupNow()&&snap.match==Snapshot::save);
    other.key=17;assert(!lookupNow()&&!snap.shell());other.key=11;
    row.kept=3;assert(!lookupNow());row.kept=255;
    block.slot[5].damage=std::numeric_limits<float>::quiet_NaN();assert(!lookupNow());
    block.slot[5].damage=1;
    block.control[11]=0x77;assert(!lookupNow());block.slot[11]=block.slot[5];assert(!lookupNow());
    row.damage.occupied=1;block.control[11]=0xff;assert(lookupNow());
    row.damage.buckets=65535;assert(!lookupNow());row.damage.buckets=1;
    index.count=9;assert(!lookupNow());index.count=2;
    swapped=true;assert(!lookupNow()&&!snap.shell());
    puts("PASS stored part reader, serial and key, ambiguity, invalid metadata, unavailable detail, invalid float, duplicate part, changed row");
}
