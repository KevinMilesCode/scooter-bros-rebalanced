{
    using namespace nicknames;
    constexpr uint32_t a=label("veh_last_name_",19),b=label("veh_last_name_",6);
    static_assert(a==0x18da80ad&&b==0xf476ce8c);
    static_assert(label("veh_name_",13)==0x11020859&&label("veh_name_",55)==0x001a61f6);
    Cache cache;
    auto fake=[&](uint32_t key,char* buffer,unsigned size){
        const char* text=key==a?"Dream":key==b?"Car":"Turbo";
        return unsigned(std::snprintf(buffer,size,"%s",text));
    };
    assert(!cache.read(0,0).text[0]&&!cache.pending);
    assert(!cache.read(0x12345678,0).text[0]&&!cache.pending);
    assert(!cache.read(b,a).text[0]&&!cache.read(a,0x001a61f6).text[0]&&cache.pending==3);
    assert(cache.resolve(fake)&&cache.pending==1);
    assert(!cache.read(a,b).text[0]&&cache.resolve(fake)&&!cache.pending);
    assert(!std::strcmp(cache.read(a,b).text,"Dream Car"));
    assert(!std::strcmp(cache.read(0,a).text,"Dream"));
    assert(!std::strcmp(cache.read(b,0).text,"Car"));
    assert(!std::strcmp(cache.read(0x001a61f6,b).text,"Turbo Car"));
    assert(!cache.read(a,0x12345678).text[0]&&!cache.resolve(fake));
    assert(printable("Élan",5)&&!printable("~n~",3)&&!printable("a\nb",3));
    assert(!printable("\xc0\x80",2)&&!printable("\xed\xa0\x80",3)&&!printable("\xf4\x90\x80\x80",4));
    assert(!printable("\xc3",1)&&!printable("ab",1)&&!printable("a\0b",3));
    const auto absent=label("veh_last_name_",63);
    for(unsigned i=0;i<5;i++){
        assert(!cache.read(a,absent).text[0]);
        assert(cache.pending==unsigned(i<3));
        assert(!cache.resolve([](uint32_t,char*,unsigned){return UINT64_MAX;}));
    }
    invoice::Bill bill{"Granger","Moderate damage",100,1,638,128,invoice::available,true,0,0,true,true};
    auto prior=bill;
    assert(bill.same(prior)&&bill.compare()&&bill.total()==101&&bill.repairTotal()==867);
    bill.only=false;
    assert(!bill.same(prior)&&bill.compare()&&bill.total()==867&&bill.deliveryTotal()==101);
    prior=bill;bill.nick=cache.read(a,b);assert(!bill.same(prior));
    prior=bill;bill.list.nick[4]=cache.read(b,a);assert(!bill.same(prior));
    prior=bill;bill.list.nick[4]=cache.read(b,a);assert(bill.same(prior));
    bill.list.health[4]=pricing::Damage::severe;assert(!bill.same(prior));
    bill.state=invoice::funds;assert(bill.compare());
    for(auto s:{invoice::invalid,invoice::checking,invoice::preview,invoice::sending}){
        bill.state=s;assert(!bill.compare());
    }
    bill.state=invoice::available;bill.choices=false;assert(!bill.compare());
    bill.choices=true;bill.repair=bill.markup=0;assert(!bill.compare());
    puts("PASS  $101 and $867 options, selected total, single-service states, name redraw, mixed words, malformed labels and bounded retries");
}
