{
    assert(!writeCount);
    auto word=[](unsigned off){uint32_t w;std::memcpy(&w,data+off,4);return w;};
    auto choose=[&](uint32_t key){
        put(0x500,0xb841988cu);put(0x504,0u);put(0x508,key);
        selectEvent();
    };
    auto openList=[&](){
        std::memset(data,0,sizeof data);
        put(0,arena+0x780);put(0x798,0xfad8c5f9u);put(0x7f0,uint16_t(464));
        put(8,1u);put(12,0xbb08193cu);put(0xc0,arena+0x400);put(0x410,2u);
        put(0xd0,8u);put(0xe8,uint64_t(0x01a1ae9ab2380f78ULL));put(0x100,123u);put(0x104,9u);
        put(0x180,arena+0x200);put(0x188,arena+0x300);put(0x208,1u);put(0x20c,0xc44a10d7u);
        put(0x300,arena+0x880);put(0x898,0x63bcde79u);put(0x8f0,uint16_t(184));
        put(0x308,1u);put(0x30c,0xbb08193cu);put(0x310,0xb05c3242u);
        put(0xfc,295u);put(0x120,295u);put(0x128,1u);
        put(0x15c,100u);put(0x160,125u);put(0x164,450u);put(0x168,12500u);put(0x16c,100u);
        put(0x614,8u);put(0x620,9u);
        step();step();step();
    };
    auto servicePage=[&](bool premium){
        put(0x310,0x3d4d7e7bu);put(0x150,word(0x120));
        put(premium?0x144:0x14c,1u);
        auto& hook=watch[25];
        assert(!hook.pre(25,hook.hash,nullptr,0,nullptr));step();
    };
    health=.8478f;value=25500;modified=false;drivingMock=true;
    logOn=true;messages.clear();choose(0xe15de0a1);openList();
    uint64_t hashes[]={0x01a1ae9ab2380f78ULL,0x1226efafee3cce80ULL};
    for(auto model:hashes)for(unsigned k:{41u,42u})assert(!watch[k].pre(k,watch[k].hash,&model,1,nullptr));
    step();says("GarageListV1 rows=2 names=2");const auto hidesAt=hides;
    // Inspect the pixels the host received. The stock repair amount stays
    // constant while the verified car changes condition.
    step();step();step();
    assert(rowMarker[0]==0xff9847&&rowMarker[1]==0xb7b2bf);
    health=.93f;step();assert(rowMarker[0]==0xffdc59);
    health=.42f;step();assert(rowMarker[0]==0xff686f&&markEdge[0]==0xff686f);
    health=.3f;carDisabled=true;step();assert(rowMarker[0]==0x121015&&markEdge[0]==0xff686f);
    health=.15f;carTotaled=true;step();assert(rowMarker[0]==0xff686f&&markEdge[0]!=0xff686f);
    carDisabled=carTotaled=false;
    health=1;step();assert(rowMarker[0]==0xb7b2bf);
    put(0xfc,0u);put(0x120,0u);step();assert(rowMarker[0]==0x64e6a4);
    put(0xfc,295u);step();assert(rowMarker[0]==0xb7b2bf);
    put(0x120,295u);health=.8478f;step();assert(rowMarker[0]==0xff9847);
    put(0xd0,999u);step();assert(rowMarker[0]==0xb7b2bf);
    puts("PASS  picker distinguishes six conditions, missing car, inconsistent records and changed registration");
    put(0xd0,0u);step();assert(phoneVisible&&hides==hidesAt);
    put(0xd0,8u);put(0x130,5u);step();says("unavailable=1");assert(phoneVisible&&hides==hidesAt);
    put(0x130,0u);step();
    says("VehiclePageV1 record=8 before_delivery=766 position=1 count=2");assert(phoneVisible);
    put(0x118,1u);step();says("position=2 count=2");put(0x118,0u);step();
    put(0x114,1u);step();says("AvailabilityV1 page=list record=8 codes=1/0/0");
    put(0x114,0u);step();
    replacement=false;step();assert(!phoneVisible);replacement=true;step();assert(phoneVisible);
    puts("PASS  Scooter Bros picker shows current repair plus fee, advances through rows and obeys replacement toggle");
    put(0x798,1u);choose(0x2550b557);assert(!writeCount);put(0x798,0xfad8c5f9u);
    put(0xd0,999u);choose(0x2550b557);assert(!writeCount);put(0xd0,8u);
    put(0x130,5u);choose(0x2550b557);assert(!writeCount);put(0x130,0u);
    choose(0x2550b557);choose(0x2550b557);
    assert(word(0xfc)==766&&word(0x120)==766&&word(0x128)==1&&writeCount==2);
    servicePage(false);says("dollar_equivalent=867");
    choose(0x728e4b44);assert(word(0xfc)==295&&word(0x120)==295&&word(0x150)==295);
    // 0.10.0, SARC0015. The first service frame matched, then the
    // two request amounts were rebuilt. Simulate both early and late copies.
    for(bool early:{false,true}){
        openList();put(0xfc,190u);put(0x120,190u);choose(0x2550b557);
        if(!early)servicePage(false);
        put(0x310,0x3d4d7e7bu);put(0x14c,1u);
        put(0x120,190u);put(0x150,190u);messages.clear();step();step();
        assert(word(0xfc)==766&&word(0x120)==(early?766u:190u)&&word(0x150)==word(0x120)&&phoneVisible);
        if(early){says("stage=7");says("refreshes=1");}
        choose(0x728e4b44);
        assert(!phoneVisible&&word(0xfc)==190&&word(0x120)==190&&word(0x150)==190);
    }
    openList();choose(0x2550b557);servicePage(false);
    put(0x120,191u);put(0x150,191u);step();
    assert(word(0x120)==191&&word(0x150)==191&&phoneVisible);
    choose(0x07d79629);assert(word(0x508)==0x728e4b44);
    puts("PASS  late Granger $190 pair restored to $766, changed $191 refused, Back restores quote");
    // Live run 20261226-225424-116712. The first review used $165,
    // the next frame reset just +120, and +150 followed it repeatedly.
    health=.95f;openList();put(0xfc,165u);put(0x120,165u);
    messages.clear();choose(0x2550b557);servicePage(false);
    says("total=330 state=1");const auto paintsBefore=pages;
    const auto writesAtReview=writeCount;
    for(int iteration=0;iteration<180;++iteration){
        put(0x120,165u);put(0x150,iteration%2?165u:229u);
        step();assert(phoneVisible&&pages==paintsBefore);
    }
    assert(writeCount==writesAtReview&&balance==50000&&!charges);
    choose(0x07d79629);assert(word(0x508)==0x07d79629&&word(0xfc)==229&&word(0x120)==229&&word(0x150)==229);
    put(0x120,165u);put(0x150,165u);
    uint64_t flag=0x1788b774;
    assert(!watch[11].pre(11,watch[11].hash,&flag,1,nullptr));
    assert(word(0x120)==229&&word(0x150)==229);
    const int once=writeCount;
    assert(!watch[11].pre(11,watch[11].hash,&flag,1,nullptr)&&writeCount==once);
    step();balance-=330;step();says("quoted_equivalent=330 observed_decrease=330");balance=50000;
    openList();put(0xfc,165u);put(0x120,165u);choose(0x2550b557);servicePage(false);
    put(0x120,166u);put(0x150,166u);messages.clear();step();
    says("total=330 state=3");assert(phoneVisible&&!charges);choose(0x728e4b44);
    assert(word(0x120)==166&&word(0x150)==166&&!phoneVisible);
    puts("PASS  $330 review stays visible through 180 stock refreshes, no repeated writes or debits, unexpected cost stays visibly disabled");
    // Real 0.9.2 sequence. The game copied the stock value back into
    // both list fields and into the new service field before display.
    health=.893f;openList();put(0x128,0u);put(0xfc,185u);put(0x120,185u);
    choose(0x2550b557);assert(word(0x120)==229);
    put(0xfc,185u);put(0x120,185u);put(0x150,185u);
    put(0x310,0x3d4d7e7bu);put(0x14c,1u);
    uint64_t unlockKey=0x01bad7d5u;
    auto& unlockWatch=watch[10];
    assert(!unlockWatch.pre(10,unlockWatch.hash,&unlockKey,1,nullptr));
    assert(word(0xfc)==229&&word(0x120)==229&&word(0x150)==229);
    messages.clear();step();says("dollar_equivalent=329");
    says("ServicePageV1 record=8 total=329 state=1 selected=1");
    assert(phoneVisible);unsigned rendered=pages;step();assert(pages==rendered);

    choose(0x728e4b44);assert(word(0xfc)==185&&word(0x120)==185&&word(0x150)==185);
    assert(!phoneVisible&&hides);
    health=.8478f;
    openList();choose(0x2550b557);servicePage(false);assert(phoneVisible);
    replacement=false;step();assert(!phoneVisible&&word(0x120)==295&&word(0x150)==295);
    openList();choose(0x2550b557);servicePage(true);
    assert(!phoneVisible&&word(0x144)==1&&word(0x14c)==0&&word(0x150)==295);
    choose(0x07d79629);assert(word(0x508)==0x07d79629);
    replacement=true;
    openList();choose(0x2550b557);paintFails=true;servicePage(false);
    assert(!phoneVisible);choose(0x07d79629);
    assert(word(0x508)==0x728e4b44&&word(0x120)==295);paintFails=false;
    openList();choose(0x2550b557);put(0xfc,295u);put(0x120,295u);
    failWrite=writeCount+3;servicePage(false);failWrite=0;
    assert(phoneVisible);
    choose(0x728e4b44);assert(word(0xfc)==295&&word(0x120)==295&&word(0x150)==295);
    puts("PASS  $285 stock rebuild becomes $329 on the phone, no redraw when stable, Back, toggle restores Premium, failed page prevents modified payment");
    openList();choose(0x2550b557);servicePage(true);
    assert(word(0x144)==0&&word(0x14c)==1);
    choose(0x07d79629);assert(word(0x508)==0x728e4b44&&word(0x144)==1&&word(0x14c)==0);
    assert(word(0x120)==295&&word(0x168)==12500);
    openList();failWrite=writeCount+2;choose(0x2550b557);assert(word(0xfc)==295&&word(0x120)==295);failWrite=0;
    openList();choose(0x2550b557);servicePage(false);put(0x150,295u);
    choose(0x07d79629);assert(word(0x508)==0x728e4b44&&word(0x120)==295);
    openList();put(0xfc,0u);put(0x120,0u);choose(0x2550b557);servicePage(false);
    assert(!word(0x150)&&!word(0x120)&&word(0x15c)==100);choose(0x728e4b44);
    openList();choose(0x2550b557);servicePage(false);put(0x128,2u);
    choose(0x07d79629);assert(word(0x508)==0x728e4b44&&word(0x120)==295);
    openList();put(0x100,999u);step();choose(0x2550b557);servicePage(false);
    assert(word(0x150)==295);choose(0x728e4b44);
    openList();choose(0x2550b557);put(0x614,801u);servicePage(false);
    choose(0x07d79629);assert(word(0x508)==0x728e4b44&&word(0x120)==295);
    // Availability may change between the service page and the button.
    for(unsigned field:{0x114u,0x130u,0x158u}){
        openList();choose(0x2550b557);servicePage(false);put(field,1u);
        choose(0x07d79629);
        assert(word(0x508)==0x728e4b44&&word(field)==1);
        assert(word(0xfc)==295&&word(0x120)==295&&word(0x150)==295);
    }
    openList();choose(0x2550b557);servicePage(false);put(0xd0,999u);
    int writesBefore=writeCount;
    choose(0x07d79629);
    assert(word(0x508)==0x728e4b44&&word(0xd0)==999&&writeCount==writesBefore+1);
    openList();put(0x114,1u);choose(0x2550b557);paintFails=true;servicePage(false);
    assert(!phoneVisible);choose(0x07d79629);
    assert(word(0x508)==0x728e4b44&&word(0x120)==295);paintFails=false;
    // A clean fee used to bypass the ownership scan. Revalidate both
    // the location and registration at the final native Request.
    auto cleanReview=[&](){
        openList();put(0xfc,0u);put(0x120,0u);step();choose(0x2550b557);servicePage(false);step();
    };
    cleanReview();choose(0x07d79629);assert(word(0x508)==0x07d79629);
    // Disabling the mod in the same save showed a $160 native garage
    // request with codes 2/0/0. Recheck native restrictions at submission.
    auto garageReview=[&](){
        openList();put(0x114,2u);put(0xfc,0u);put(0x120,0u);put(0x128,60u);
        messages.clear();step();says("unavailable=0");
        choose(0x2550b557);servicePage(false);step();says("total=160 state=1");
    };
    for(unsigned field:{0x114u,0x130u,0x158u}){
        garageReview();put(field,field==0x114?0u:5u);choose(0x07d79629);
        assert(word(0x508)==0x728e4b44&&balance==50000);
    }
    garageReview();choose(0x07d79629);assert(word(0x508)==0x07d79629);
    puts("PASS  garage delivery with $60 distance, changed section and both native restrictions");
    auto toolRow=[&](unsigned row){
        put(0x500,0x984750e7u);put(0x504,row);put(0x508,0u);selectEvent();step();
        put(0x500,0xb841988cu);put(0x504,row);put(0x508,0xaf0b18d6u);selectEvent();
    };
    {
        // The game's two Choose Name fields change only the display, never
        // the selected registration or the Request amount.
        assert(nameCalls==0);
        put(8,0u);step();choose(0xe15de0a1);openList();
        put(0xfc,0u);put(0x120,0u);step();choose(0x2550b557);servicePage(false);step();
        toolRow(3);put(0x310,0xe73ebaecu);step();step();
        // Each word opens a nested chooser before returning to Rename.
        for(unsigned slot=0;slot<2;++slot){
            put(0x310,0x9004aaedu);step();step();
            put(0x310,0xe73ebaecu);step();step();
        }
        put(0x618,0x18da80adu);put(0x61c,0xf476ce8cu);
        messages.clear();servicePage(false);step();step();
        says("action=3 named=1");says("record=8 total=101 state=1 selected=0");assert(nameCalls==2&&balance==50000&&!charges);
        choose(0x728e4b44);put(0x310,0xb05c3242u);messages.clear();
        for(int i=0;i<6;i++)step();
        says("VehiclePageV1 record=8");says("named=1");
        assert(nameCalls==2&&phoneVisible);
        put(0xd0,999u);messages.clear();step();says("named=0");
        assert(!charges&&balance==50000);
        puts("PASS  native Rename returns to the same row, label lookup in VISE tick, picker refresh and no name on wrong registration");
    }
    // A changed vehicle during the chooser invalidates the quote, even
    // if the first vehicle is back when the service page is redrawn.
    for(unsigned offset:{0xd0u,0xe8u,0x100u,0x104u}){
        cleanReview();toolRow(3);put(0x310,0xe73ebaecu);step();
        const auto old=word(offset);
        put(0x310,0x9004aaedu);put(offset,old+1u);step();
        put(offset,old);put(0x310,0xe73ebaecu);step();
        messages.clear();servicePage(false);step();says("record=8 total=0 state=3");
        choose(0x07d79629);assert(word(0x508)==0x728e4b44&&!charges&&balance==50000);
    }
    puts("PASS  a changed registration inside the word chooser invalidates the original order");
    for(unsigned row:{1u,2u,3u}){
        cleanReview();toolRow(row);
        assert(word(0x508)==(row==1?0x728e4b44u:0xaf0b18d6u)&&balance==50000);
        choose(0x728e4b44);
    }
    cleanReview();put(0xd0,999u);toolRow(2);
    assert(word(0x508)==0x728e4b44&&balance==50000);
    for(unsigned row:{2u,3u}){
        cleanReview();toolRow(row);
        if(row==3){
            put(0x310,0xe73ebaecu);step();step();
            messages.clear();servicePage(false);step();says("action=3");
        }
        choose(0x728e4b44);
        messages.clear();garageReview();says("total=160 state=1 selected=1 choices=0 only=0 action=0");
        toolRow(row);choose(0x728e4b44);
        openList();put(0x130,5u);step();choose(0x2550b557);messages.clear();servicePage(false);
        says("action=0");choose(0x07d79629);assert(word(0x508)==0x728e4b44&&balance==50000);
    }
    puts("PASS  opening another car starts at Request even after GPS or Rename and on a refused car");
    puts("PASS  native vehicle tools require matching identity and focus. Premium row exits.");
    for(unsigned field:{0x614u,0x620u,0x624u,0x628u,0x62cu}){
        cleanReview();put(field,100u);choose(0x07d79629);
        assert(word(0x508)==0x728e4b44&&balance==50000);
    }
    cleanReview();removed=true;choose(0x07d79629);removed=false;assert(word(0x508)==0x728e4b44);
    cleanReview();choose(0x728e4b44);
    for(unsigned section:{0u,1u,2u})for(bool member:{false,true})for(unsigned cost:{0u,295u}){
        impounded=true;openList();put(0x60c,0x2255fa35u);put(0x628,0xd6b5e984u);
        put(0x114,section);
        put(0xfc,cost);put(0x120,cost);put(0x62c,cost);step();
        messages.clear();choose(0x2550b557);servicePage(member);step();
        says("unique=1 location=5");says("total=0 state=3");
        choose(0x07d79629);assert(word(0x508)==0x728e4b44&&word(0x150)==cost&&balance==50000);
        impounded=false;
    }
    puts("PASS  in-person impound pickup only across all sections, clean and damaged, dollars and credits");
    puts("PASS  clean service uses final ownership check, expired slot, flags, property and condition cancel before payment");
    health=.8478f;openList();step();
    // A profile/slot preview read after leaving a damaged vehicle is not a load.
    openList();seated=false;carLoaded=false;step();
    pengvin_save_blobs_t previewRead{};
    previewRead.title_touches=[](uintptr_t,pengvin_utf8_t key){assert(str(key)=="Save Game Data");return false;};
    saves.on_read(0,PENGVIN_UTF8_LIT("Player"),&story);step();
    saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&previewRead);step();
    messages.clear();put(0xfc,315u);put(0x120,315u);choose(0x2550b557);servicePage(false);
    assert(word(0x150)==766);says("dollar_equivalent=867");
    saves.on_read(0,PENGVIN_UTF8_LIT("Player"),&story);step();
    choose(0x728e4b44);assert(word(0x120)==315);
    put(0x310,0xb05c3242u);step();
    for(int i=0;i<608;++i)step();
    choose(0x2550b557);servicePage(false);
    assert(word(0x150)==315);choose(0x728e4b44);
    carLoaded=true;seated=true;openList();seated=false;carLoaded=false;
    saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);
    openList();choose(0x2550b557);servicePage(false);
    assert(word(0x150)==295);choose(0x728e4b44);
    // An already loaded vehicle can be measured even without a driver sample.
    lastLoaded=true;carLoaded=true;health=.94f;
    openList();choose(0x2550b557);servicePage(false);
    assert(word(0x150)==229);choose(0x728e4b44);
    health=.783f;openList();choose(0x2550b557);servicePage(false);
    assert(word(0x150)==766);choose(0x728e4b44);
    health=1.f;openList();choose(0x2550b557);servicePage(false);
    assert(word(0x150)==295);choose(0x728e4b44);
    puts("PASS  profile and metadata reads preserve damage, story load clears it, on-foot live lookup replaces stale health");
    health=.8478f;lastLoaded=false;seated=true;
    balance=866;openList();choose(0x2550b557);servicePage(false);messages.clear();step();
    says("total=867 state=4");choose(0x07d79629);assert(word(0x508)==0x728e4b44&&balance==866);
    balance=867;openList();choose(0x2550b557);servicePage(false);step();
    choose(0x07d79629);assert(word(0x508)==0x07d79629&&balance==867);
    balance=50000;
    puts("PASS  $867 service denied at $866 and passed to the title at exact funds");
    openList();logOn=false;step();choose(0x2550b557);servicePage(false);
    assert(word(0x150)==766);choose(0x07d79629);
    assert(word(0x508)==0x07d79629&&word(0x120)==766&&charges==0);
    assert(balance==50000);
    puts("PASS  pre-selection repair, rollback, dollar fields, credit preview lock, stale quotes, ordinary Request passed through without debit");

    // A matching model and variant alone cannot identify the registered car.
    logOn=true;health=.8f;
    for(unsigned scenario=0;scenario<4;++scenario){
        saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);
        noLink=scenario==0;wrongCar=scenario==1;messages.clear();
        openList();choose(0x2550b557);servicePage(false);step();
        if(scenario>=2)assert(word(0x150)==766);
        if(scenario==2)wrongGroup=true;
        if(scenario==3)noLink=true;
        choose(0x07d79629);
        assert(word(0x508)==0x728e4b44&&word(0x120)==295&&balance==50000&&!charges);
        noLink=wrongCar=wrongGroup=false;
    }
    puts("PASS  unregistered twin, different registration and changed or lost ownership at confirmation cancel the phone repair");
    const int priorWrites=writeCount;
    for(int sample=0;sample<3;++sample){
        saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);
        noLink=true;seated=true;emptySeat=false;carLoaded=true;logOn=sample!=2;
        put(8,0u);step();step();messages.clear();
        seated=false;emptySeat=true;carLoaded=sample!=1;
        openList();put(0x130,5u);step();step();
        if(logOn)says("AvailabilityV1 page=list record=8 codes=0/5/0");
        else assert(messages.find("AvailabilityV1")==std::string::npos);
        assert(!charges&&balance==50000&&writeCount==priorWrites);
    }
    noLink=emptySeat=false;seated=carLoaded=true;
    puts("PASS  unregistered vehicles, availability changes and logging off do not submit orders or write prices");
    deliveryMock=true;logOn=true;health=.8f;
    // The capture previously used by 0.15.0 will not pass the native
    // retained-state check even with all the correct part values.
    {
        U oldArgs[]={carId,4,1},key[2]{},answer[2]{};
        assert(fixture::invoke(0xB06B500DCD937238,oldArgs,3,key,2)&&tempState&&copyFlags==0xffffffffu);
        U applyArgs[]={carId,4,key[0],2};
        assert(fixture::invoke(0x14E5F2782BB15189,applyArgs,4,answer,2)&&answer[0]==0&&!tempApplies);
        tempState=false;tempCopies=0;copyFlags=0;
    }
    puts("PASS  0.15.0 damage copy rejected by retained-state check, restore must use the paired capture and release");
    auto reviewDelivery=[&](){
        openList();messages.clear();choose(0x2550b557);servicePage(false);step();
        says("option=1");says("total=101 state=1");
    };
    auto direction=[&](unsigned button){padButtons=button;step();padButtons=0;step();};
    deliveryMock=true;openList();choose(0x2550b557);messages.clear();servicePage(false);step();
    says("choices=1 only=1");assert(activeOption==1);
    direction(PENGVIN_PAD_DPAD_RIGHT);assert(activeOption==2);
    direction(PENGVIN_PAD_DPAD_LEFT);assert(activeOption==1);
    choose(0x728e4b44);
    balance=100;openList();choose(0x2550b557);servicePage(false);messages.clear();step();step();
    choose(0x07d79629);assert(word(0x508)==0x728e4b44&&balance==100);
    balance=101;
    reviewDelivery();direction(PENGVIN_PAD_DPAD_RIGHT);says("total=867 state=4");
    direction(PENGVIN_PAD_DPAD_LEFT);choose(0x728e4b44);assert(word(0x120)==295&&balance==101);
    reviewDelivery();shellDamage=48;choose(0x07d79629);assert(word(0x508)==0x728e4b44);
    shellDamage=46.077f;
    for(unsigned off:{0x130u,0x158u}){
        reviewDelivery();put(off,1u);choose(0x07d79629);assert(word(0x508)==0x728e4b44&&balance==101);
    }
    reviewDelivery();failWrite=writeCount+2;choose(0x07d79629);failWrite=0;
    assert(word(0x508)==0x728e4b44&&word(0x120)==295&&word(0xfc)==295&&word(0x150)==295);
    for(unsigned slot=38;slot<41;++slot){
        balance=101;reviewDelivery();
        put(0x120,295u);put(0x150,295u);step();
        choose(0x07d79629);assert(word(0x508)==0x07d79629&&!word(0xfc)&&!word(0x120)&&!word(0x150));
        put(0x120,295u);put(0x150,295u);
        assert(!watch[11].pre(11,watch[11].hash,&flag,1,nullptr)&&!word(0x120)&&!word(0x150));
        step();balance=0;step();says("quoted_equivalent=101 observed_decrease=101");
        auto& call=watch[slot];
        const unsigned n=slot==38?4:5;
        U args2[]={carId,4,10,511,3},answer=0;
        args2[n-1]=3;
        auto apply=[&](){return call.pre(slot,call.hash,args2,n,&answer);};
        assert(!apply());args2[2]=9;
        assert(apply()&&answer==1&&args2[n-1]==3);assert(!apply());
        assert(restored==slot-37&&charges==0);
        step();step();says("matching_damage=1 read=1 expected=1");
    }
    assert(!tempState&&tempCopies==3&&tempDeletes==3);
    balance=101;noTemp=true;reviewDelivery();choose(0x07d79629);
    assert(word(0x508)==0x728e4b44&&word(0x120)==295&&!tempState&&balance==101);noTemp=false;
    // Reproduce the 0.13.0 delivery. No state handler is called, the
    // original is cleared, and the registered car returns completely clean.
    reviewDelivery();choose(0x07d79629);
    assert(tempState&&word(0x508)==0x07d79629);put(8,0u);step();
    shellDamage=0;health=1;step();assert(!tempApplies);
    wrongCar=true;balance=0;step();step();assert(!tempApplies&&tempState);
    wrongCar=false;mounted[1]=0;step();step();step();
    assert(!fitCalls);step();step();step();step();
    assert(fitCalls==1&&mounted[1]==0xf6f10845);
    says("PlateV2 original fittings observed");
    says("HandoffV3 restore accepted");says("matching_damage=1 read=1 expected=1");
    says("PlateV1 stage=delivery-source text=present glyphs=present");
    says("PlateV1 stage=delivery-copy text=same glyphs=same");
    says("PlateV1 stage=delivery-arrival text=same glyphs=same");
    says("PlateV1 stage=delivery-after text=same glyphs=same");
    assert(tempApplies==1&&health==.8f&&tempDeletes==4&&!tempState&&charges==0);
    balance=101;reviewDelivery();choose(0x07d79629);assert(tempState);
    balance=20;step();step();assert(tempApplies==1&&!tempState&&tempDeletes==5);
    // On foot while the courier drives. Ignore the car until the driver
    // leaves. Never apply the stored condition over a new impact.
    balance=101;reviewDelivery();choose(0x07d79629);assert(tempState);
    put(8,0u);seated=false;lastLoaded=true;balance=0;health=1;shellDamage=0;
    step();step();step();assert(tempApplies==1&&tempState);
    emptySeat=true;shellDamage=.25f;step();assert(tempApplies==1&&tempState);
    shellDamage=0;step();step();step();
    assert(tempApplies==2&&health==.8f&&tempDeletes==6&&!tempState&&charges==0);
    seated=true;lastLoaded=false;emptySeat=false;
    puts("PASS  no scripted restore, independent copy, exact fare, wrong car, missing copy, wrong charge, courier exit, new impact, one restore and cleanup");
    // Delivered behind the player. The previous vehicle is unavailable,
    // a different registration has the same model, variant and low ID,
    // and the returned car is beyond the first batch of the nearby list.
    balance=101;reviewDelivery();choose(0x07d79629);assert(tempState);
    put(8,0u);seated=false;lastLoaded=false;health=1;shellDamage=0;
    nearbyCalls=nearbyReads=0;nearbyCount=513;nearbyRows[0]=703;nearbyRows[1]=4;
    nearbyRows[24]=carId;nearbyRows[25]=4;
    step();step();assert(nearbyCalls==0);
    balance=0;step();step();assert(nearbyCalls&&nearbyReads==0&&tempApplies==2);
    nearbyCount=13;wrongGroup=true;step();step();assert(nearbyReads==2&&tempApplies==2);
    wrongGroup=false;step();step();assert(tempApplies==2&&tempState);
    says("HandoffV2 waiting for driver seat to clear");
    auto polls=nearbyCalls;
    emptySeat=true;step();assert(!seated&&tempApplies==3&&tempDeletes==7&&!tempState&&nearbyCalls==polls);
    says("HandoffV2 source=nearby seated=0");step();step();says("matching_damage=1 read=1 expected=1");
    assert(nearbyCalls==polls&&charges==0);
    assert(fitCalls==1);says("PlateV2 fittings unchanged");
    puts("PASS  delivery with missing plate hardware refits only original empty slot once and verifies, intact hardware untouched");
    nearbyCount=0;seated=true;emptySeat=false;
    puts("PASS  on-foot return without last vehicle, invalid list, same-model decoy, full registration, courier exit, one restore and no scan after");
    balance=50000;reviewDelivery();direction(PENGVIN_PAD_DPAD_RIGHT);says("total=867 state=1");
    choose(0x07d79629);assert(word(0x508)==0x07d79629&&word(0x150)==766);
    U untouched[]={carId,4,9,3},answer=0;
    assert(!watch[38].pre(38,watch[38].hash,untouched,4,&answer)&&restored==3);
    reviewDelivery();choose(0x07d79629);
    saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);
    assert(!watch[38].pre(38,watch[38].hash,untouched,4,&answer)&&restored==3);
    step();assert(tempState&&tempDeletes==7);tempState=false;
    for(unsigned reason=0;reason<5;reason++){
        balance=101;reviewDelivery();choose(0x07d79629);assert(tempState);
        put(8,0u);step();health=1;shellDamage=0;balance=0;step();step();
        assert(!tempState);
        const auto plate=plateBytes;
        mounted[1]=reason==0?0x65bfe5e1:0;
        if(reason==1)wrongGroup=true;
        if(reason==2)plateBytes=77;
        if(reason==3)saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);
        for(int n=0;n<10;n++){
            if(reason==4&&n==2)mounted[1]=0xf6f10845;
            step();
        }
        assert(fitCalls==1);wrongGroup=false;plateBytes=plate;mounted[1]=0xf6f10845;
    }
    puts("PASS  replacement plate, changed GUID, changed lettering, save change and spontaneous reattachment prevent fitting");
    const unsigned priorCopies=tempCopies,priorApplies=tempApplies;
    for(bool hadPlate:{true,false}){
        mounted[1]=hadPlate?0xf6f10845:0;
        balance=50000;health=.8f;step();
        reviewDelivery();direction(PENGVIN_PAD_DPAD_RIGHT);choose(0x07d79629);
        assert(word(0x508)==0x07d79629&&word(0x150)==766&&!tempState);
        put(8,0u);mounted[1]=0;step();
        assert(!watch[38].pre(38,watch[38].hash,untouched,4,&answer));
        balance-=867;step();step();assert(fitCalls==(hadPlate?1u:2u));
        health=1;for(int k=0;k<11;k++)step();
        says("PlateV2 repair arrival verified, no damage replay");
        assert(fitCalls==2&&mounted[1]==(hadPlate?0xf6f10845u:0u)&&balance==49133);
        assert(!tempState&&tempCopies==priorCopies&&tempApplies==priorApplies&&health==1&&!charges);
    }
    puts("PASS  $867 delivery with repair, no retained state or damage replay, no new plate when originally absent");
    mounted[1]=0xf6f10845;health=.8f;balance=50000;
    deliveryMock=false;
    openList();put(0x130,5u);step();choose(0x2550b557);messages.clear();servicePage(false);
    says("state=3");assert(phoneVisible);choose(0x07d79629);assert(word(0x508)==0x728e4b44&&word(0x120)==295);
    put(8,0u);step();
    // Live 0.13.0 Granger list. Slot 1 had no vehicle identity. The
    // unavailable Buggy and Tulip still occupy native offsets 2 and 3.
    choose(0xe15de0a1);openList();messages.clear();
    uint64_t garageModels[]={0x1226efafee3cce80ULL,0x10b562dec1e138aaULL,0x3d45e1e69ec09232ULL};
    for(unsigned i=0;i<3;++i){
        auto model=garageModels[i];
        if(i)watch[43].post(43,watch[43].hash,nullptr,1,&model);
        for(unsigned k:{41u,42u})assert(!watch[k].pre(k,watch[k].hash,&model,1,nullptr));
    }
    put(0x410,4u);put(0xe8,garageModels[0]);step();
    says("rows=4 names=3 pairs=3 items=2 selected=0 displayed=3");says("position=1 count=3");
    unsigned steady=hides;assert(!presses);
    padButtons=PENGVIN_PAD_DPAD_DOWN;
    put(0x118,1u);put(0xd0,0u);put(0xe8,uint64_t(0));step();
    assert(!presses&&navBlocks==1&&!controlTaps);
    padButtons=0;
    auto nextTick=[&](){cb.tick(0,111,1./60,true);};
    nextTick();assert(controlTaps==1&&controlKey==0x82196002);
    nextTick();assert(!presses&&controlTaps==1&&phoneVisible&&hides==steady);
    put(0xd0,42u);put(0x118,2u);put(0xe8,garageModels[1]);put(0x130,5u);step();
    says("position=2 count=3 photo=0 unavailable=1");
    // In 0.15.0 the group transition invalidated area before update.
    put(0x114,UINT32_MAX);put(0xd0,0u);put(0xe8,uint64_t(0));step();
    assert(controlTaps==2&&controlKey==0xd2ee3b1e&&!presses);
    put(0x114,0u);put(0xd0,8u);put(0x118,0u);put(0xe8,garageModels[0]);step();
    assert(!releases&&!presses);
    padButtons=PENGVIN_PAD_DPAD_DOWN;put(0x118,1u);put(0xd0,0u);put(0xe8,uint64_t(0));
    nextTick();nextTick();nextTick();
    assert(navBlocks==2&&controlTaps==2);says("GarageListV3 held down");
    padButtons=0;put(0x118,2u);put(0xd0,42u);put(0xe8,garageModels[1]);nextTick();
    // No synthetic navigation if the active table or a real record is present.
    put(0xc0,arena+0x440);put(0x450,4u);put(0x118,1u);put(0xd0,0u);put(0xe8,uint64_t(0));step();
    assert(!presses&&controlTaps==2);put(0xc0,arena+0x400);put(0xd0,42u);
    put(0x118,3u);put(0xe8,garageModels[2]);step();says("position=3 count=3");
    assert(phoneVisible&&hides==steady);
    // If the supposedly empty row names a real car, undo compaction.
    put(0x118,1u);put(0xe8,hashes[0]);step();says("position=2 count=4");
    put(8,0u);step();
    assert(!presses&&!releases&&controlTaps==2);
    puts("PASS  held pad, short tap and released direction across the divider, no keyboard events, changed table guard");
    puts("PASS  0.13.0 four-row Granger list shows three cars, retains unavailable cars and restores a real fourth car");
    puts("PASS  unavailable service blocks hidden Request and keeps custom screen during selection changes");
    noLink=false;seated=carLoaded=true;balance=50000;
    saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);step();
    #include "long_list_test.inc"
    // Quick-resuming a phone order bypasses the normal tile event.
    put(8,0u);step();step();messages.clear();
    for(auto model:hashes)for(unsigned k:{41u,42u})assert(!watch[k].pre(k,watch[k].hash,&model,1,nullptr));
    openList();says("rows=2 names=2 pairs=2");
    put(8,0u);step();step();messages.clear();
    for(auto model:hashes)for(unsigned k:{41u,42u})assert(!watch[k].pre(k,watch[k].hash,&model,1,nullptr));
    for(unsigned n=0;n<5;n++)step();
    openList();says("rows=2 names=1 pairs=0");
    put(8,0u);step();
    puts("PASS  direct phone resume uses fresh title order and rejects expired names");
    #include "membership_test.inc"
    puts("PASS  delivery only $101 vs $867, both native refusals, Back, stale parts, partial writes, three single-use state routes, unaffected repairs");
}
