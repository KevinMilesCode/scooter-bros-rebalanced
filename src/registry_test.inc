{
    registryMode=true;seated=lastLoaded=carLoaded=false;
    std::memset(data,0,sizeof data);
    put(0x614,8u);put(0x620,9u);put(0x624,0x60u);
    wreckMode=true;removed=false;health=.1f;seated=carLoaded=true;
    put(0x60c,0x2255fa35u);put(0x628,0x11111111u);put(0x62c,850u);
    put(0x624,0x4020u);
    put(0x62c,1185u);room=250;
    {
        // Separate car in the bay, previously seen wreck now in storage.
        shopScrapping=true;removed=false;carLoaded=seated=true;step();step();
        carLoaded=false;step();step();
        U keys[]={owner(),arena+0x700},result=arena+0x600;
        put(0x700,0x80000000u);put(0x70c,6u);
        put(0x808,0x100000001ULL);put(0x810,0x100000008ULL);
        put(0x828,arena+0x830);put(0x830,1ULL);
        auto lookup=[&](unsigned who=6){
            put(0x70c,who);watch[54].post(54,watch[54].hash,keys,2,&result);
        };
        auto label=[&](unsigned key,unsigned value=0,bool changed=false){
            U args[]={0xfa0954f4u,key,arena+0x800},res=0;
            put(0x838,U(value));
            assert(!watch[29].pre(29,watch[29].hash,args,3,&res));
            U field=0;std::memcpy(&field,data+0x838,8);
            assert(field==(changed?250:value));
            watch[29].post(29,watch[29].hash,args,3,&res);
            std::memcpy(&field,data+0x838,8);assert(field==value);
        };
        auto title=[&](){
            U variant=123,localized=0xc29f8f4e;
            lookup();watch[0].post(0,watch[0].hash,&variant,1,&localized);
            label(0x8170a174,localized);
        };
        auto offer=[&](){
            messages.clear();screen.clear();
            title();label(0x6a8b506d);step();step();
            says("ScrapV1 matched garage selection");says("ScrapV1 cargo and vehicle verified");
            assert(screen.find("Too damaged for resale.")!=std::string::npos);
        };
        auto dialog=[&](){
            screen.clear();lookup();lookup(14);label(0x208b8757,12965,true);
            title();lookup();label(0x04a5fc18);step();
            says("ScrapV1 matched final warning");
            assert(screen.find("SCRAP FOR $250?")!=std::string::npos);
        };
        U payload[]={owner(),arena+0x900},receipt=0;
        put(0x900,arena+0x980);put(0x990,0xef1c886300b87cd0ULL);
        put(0x908,0x644afcbeu);put(0x910,0x74b31be3u);put(0x914,0x80000000u);
        put(0x920,6u);put(0x924,0x893f984bu);put(0x928,1u);put(0x92c,0xb5a20449u);put(0x930,0x545aa73au);
        auto sell=[&](){return watch[55].pre&&watch[55].pre(55,watch[55].hash,payload,2,&receipt);};
        auto nativeOnly=[&](){
            assert(!watch[54].hash&&!watch[55].hash&&!watch[55].pre);
            auto writes=writeCount;screen.clear();messages.clear();
            label(0x92d27ca9);label(0x6a8b506d);label(0x208b8757,12965);
            step();step();assert(!sell()&&writeCount==writes&&screen.empty());
            assert(!removed&&!removals&&!credits&&balance==50000);
        };
        assert(shopActive&&!saleOptIn);nativeOnly();
        failSaleWatch=true;saleOptIn=true;step();nativeOnly();
        saleOptIn=false;step();failSaleWatch=false;
        saleOptIn=true;shopActive=false;step();step();
        assert(watch[54].post&&watch[55].pre);
        puts("PASS  no sale watches, price edits, overlays or custom payouts by default or after partial hook failure");
        lookup(7);label(0x208b8757,12965);put(0x920,7u);assert(!sell());
        put(0x920,6u);assert(!sell()&&!removed);
        lookup();label(0x208b8757,12965);assert(!sell()&&!removed);
        puts("PASS  same wreck without a shop menu selection passes through even when opted in");
        offer();saleOptIn=false;step();nativeOnly();
        saleOptIn=true;step();offer();dialog();
        saleOptIn=false;step();assert(watch[55].pre);
        padButtons=PENGVIN_PAD_B;step();padButtons=0;step();nativeOnly();
        saleOptIn=true;step();step();
        offer();dialog();padButtons=PENGVIN_PAD_B;step();step();padButtons=0;step();
        assert(sell()&&!removed&&credits==0);
        for(auto reason:{2u,6u,7u,8u,9u}){
            offer();dialog();cargoMode=reason;assert(sell()&&!removed);cargoMode=0;
        }
        offer();dialog();room=249;step();step();step();assert(sell()&&!removed);room=250;
        offer();dialog();put(0x624,0x820u);assert(sell()&&!removed);put(0x624,0x4020u);
        delayedScrap=true;offer();dialog();assert(sell()&&receipt==1001&&removed&&removals==1);
        saleOptIn=false;step();
        assert(sell()&&removals==1&&credits==0);
        for(unsigned i=0;i<12;++i)step();
        assert(credits==1&&balance==50000);
        balance+=250;delayedScrap=false;step();
        assert(credits==1&&balance==50250);
        says("scrap credit observed=250");
        assert(noticesShown.find("Vehicle scrapped for $250.\n")!=std::string::npos);
        step();assert(!watch[54].hash&&!watch[55].hash&&credits==1&&removals==1);
        shopActive=true;
        puts("PASS  sales independent of repair switch, safe cancellation and one settlement when switched off mid-sale");
        puts("PASS  shop preserves normal offers, checks exact wreck, cancel, cargo, title, review, slot and one $250 payment");
        shopScrapping=seated=false;
    }
    cargoMode=0;parked=edition=impounded=removed=registryMode=wreckMode=false;seated=carLoaded=true;
}
