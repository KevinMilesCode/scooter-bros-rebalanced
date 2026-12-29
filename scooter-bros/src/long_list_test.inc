{
    // Deliberately mix generations, the same exact model, unrelated cars
    // and a non-selectable divider. Row order always belongs to the game.
    const uint64_t types[]={hashes[0],hashes[1],0x5c47104599aa0b25ULL,0xc9b18cf6b7ccf553ULL,
        0x6d2e53bdc0867be1ULL,0x10b562dec1e138aaULL,0x72d7bf7ed381ca0cULL};
    constexpr unsigned size=36,real=34;
    auto at=[&](unsigned i){return i==real?types[0]:types[i%7];};
    for(unsigned split:{size,17u}){
        put(8,0u);step();choose(0xe15de0a1);openList();messages.clear();
        for(unsigned i=0;i<size;++i){
            uint64_t model=at(i);
            for(unsigned k:{41u,42u})assert(!watch[k].pre(k,watch[k].hash,&model,1,nullptr));
            if(i>=split)watch[43].post(43,watch[43].hash,nullptr,1,&model);
        }
        put(0x410,size+unsigned(split<size));
        auto highlight=[&](unsigned i){
            put(0x118,i+unsigned(i>=split));
            put(0xd0,i==real?8u:100u+i);put(0x104,i==real?9u:200u+i);put(0xe8,at(i));
            put(0x130,i==19?5u:0u);
            messages.clear();step();
            assert(phoneVisible&&paintedRow==(i<2?int(i):i>=size-2?int(i-size+5):2));
            says(("VehiclePageV1 record="+std::to_string(i==real?8u:100u+i)+" ").c_str());
            assert(rowMarker[paintedRow]==(i==real?0xff9847u:0xb7b2bfu));
            says("before_delivery=0 ");
            says(("position="+std::to_string(i+1)+" count=36 photo=0 unavailable="+std::to_string(i==19)).c_str());
        };
        const auto priorHides=hides;
        for(unsigned i=0;i<size;++i){
            highlight(i);
            if(i==real+1)assert(rowMarker[3]==0xff9847&&rowMarker[4]==0xb7b2bf);
            if(!i)says(split==size?"rows=36 names=36":"rows=37 names=36");
        }
        for(unsigned i=size-1;i--;)highlight(i);
        assert(priorHides==hides&&!charges);
        // Same model and preset on both final rows. A mismatched
        // registration cannot submit the tested vehicle's request.
        highlight(split==size?size-1:real);
        choose(0x2550b557);servicePage(false);step();step();
        if(split==size){
            choose(0x07d79629);assert(word(0x508)==0x728e4b44&&balance==50000&&!charges);
        }else{
            says("ServicePageV1 record=8 total=867 state=1");
            choose(0x07d79629);assert(word(0x508)==0x07d79629&&word(0x150)==766);
            step();balance-=867;step();balance=50000;
        }
        put(8,0u);step();
    }
    puts("PASS  36 cars in title order, all five highlight positions both directions, with/without divider, duplicate last model refused and correct registration accepted");
}
