    using namespace fixture;
    assert(unwatch==108&&unwatch==installedWatches);
    assert(entry(&h,&cb));
    driving=true;active=true;
    auto hit=[&](uintptr_t button){messages.clear();push[button](button,0);step();};
    auto says=[](const char* s){if(messages.find(s)==std::string::npos){std::fprintf(stderr,"Missing %s in %s\n",s,messages.c_str());assert(false);}};
    noticesShown.clear();
    hit(1);says("Garage | $1,250");says("Scooter Bros | $1,500 + delivery");
    const auto estimateShown=noticesShown;
    assert(estimateShown.find("Garage | $1,250")!=std::string::npos);
    assert(estimateShown.find("\nScooter Bros | $1,500 + delivery\n")!=std::string::npos);
    noticesShown.clear();
    modified=true;hit(1);assert(noticesShown==estimateShown);modified=false;
    assert(!charges);
    for(int i=2;i<12;i++)assert(!push[i]);
    watch[1].post(1,watch[1].hash,nullptr,0,nullptr);step();step();says("fixed=1");
    std::memset(data,0,sizeof data);
    constexpr uint64_t classes[]={0x69a0a6591f2f2000,0xf6d4fcb9b1a6f05f,0x9b813a27962797a4,0x447d103c1b7c54};
    uint64_t requestArgs[]={owner(),arena+0xa00},out=777;
    put(0xa00,arena+0xa80);
    for(unsigned i=0;i<4;i++){
        const auto& guard=watch[6+i];
        auto block=[&](){return guard.pre(6+i,guard.hash,requestArgs,2,&out);};
        put(0xa90,classes[i]);
        out=777;
        for(uint32_t fee:{0x13141aa7u,0x3de4bec2u,0xef03c121u,0x598ef90au,0xaf278d96u,0x4e3a9bafu,12500u,0u}){
            put(0xa14,fee);assert(!block()&&out==777);
        }
        put(0xa14,0x0d2057ffu);
        replacement=false;assert(!block());replacement=true;
        active=false;assert(!block());active=true;
        readable=false;assert(!block());readable=true;
        requestArgs[1]++;assert(!block());requestArgs[1]--;
        put(0xa90,classes[(i+1)%4]);assert(!block());put(0xa90,classes[i]);
        assert(!guard.pre(6+i,guard.hash,requestArgs,1,&out));
        assert(!guard.pre(6+i,guard.hash,requestArgs,2,nullptr));
        assert(!guard.pre(6+i,0,requestArgs,2,&out)&&out==777);
        assert(block()&&out==UINT64_MAX);
        assert(block()&&out==UINT64_MAX);
    }
    step();says("Premium upgrade unavailable");
    assert(charges==0&&balance==50000);
    #include "checkout_test.inc"
    #include "shop_test.inc"
    #include "registry_test.inc"
    cb.shutdown(0);assert(unwatch==installedWatches&&unwatch>=162);
    puts("PASS  typed upgrade refusal, repeated attempts, ordinary fees, unrelated $12500, disabled, bad reads, no mod debit or simulation UI");
