{
    garageMode=true;
    std::memset(data,0,sizeof data);health=.76f;modified=false;seated=true;
    value=25500;logOn=true;balance=50000;step();step();
    auto call=[&](unsigned i,const uint64_t* a,unsigned n,uint64_t& o){
        return watch[i].pre(i,watch[i].hash,a,n,&o);
    };
    uint64_t result=11;
    uint64_t blockedOffer[]={0xc0381474u,0};
    auto& keyStation=blockedOffer[0];
    assert(call(37,&keyStation,1,result)&&result==1);
    for(uint64_t other:{0xc791951bu,0x598ef90au,0xaf278d96u})
        assert(!call(37,&other,1,result));
    assert(!call(37,blockedOffer,2,result));
    for(unsigned slot:{19u,20u,21u}){
        unsigned n=slot==19?2:slot==20?5:3;
        uint64_t query[]={keyStation,0,0,0,0};
        result=11;assert(call(slot,query,n,result)&&result==0);
        assert(!call(slot,query,n-1,result));
        query[0]=0xc791951bu;assert(!call(slot,query,n,result));
        query[0]=0xaf278d96u;assert(!call(slot,query,n,result));
    }
    step();says("StationV1 repair service denied");
    // The same priced format is used for refueling. Only a proven
    // tune-up may lose the suffix. No shared text arguments are mutated.
    uint64_t caption[]={0,0x801c6bfa,arena+0xb00};
    put(0xb08,2u);put(0xb0c,2u);put(0xb10,8u);
    put(0xb28,arena+0xb38);put(0xb30,arena+0xb48);put(0xb50,29u);
    for(uint32_t item:{0xc791951bu,0x598ef90au,0xaf278d96u}){
        put(0xb40,item);assert(!call(29,caption,3,result));
    }
    put(0xb40,0xc0381474u);
    const auto writesBefore=writeCount;
    assert(call(29,caption,3,result)&&result==arena+0xbf0&&writesBefore==writeCount);
    assert(!call(29,caption,2,result)&&!call(28,caption,3,result));
    put(0xb08,1u);assert(!call(29,caption,3,result));put(0xb08,2u);
    put(0xb30,UINT64_MAX);assert(!call(29,caption,3,result));put(0xb30,arena+0xb48);
    script=false;assert(!call(29,caption,3,result));script=true;
    shopActive=false;assert(!call(29,caption,3,result));shopActive=true;
    puts("PASS  price hidden only on the disabled pump service, fuel text and arguments untouched");
    uint64_t prompt[]={99,0xd9a9b57c};
    assert(!call(31,prompt,2,result));assert(call(33,prompt,1,result)&&result==0);
    prompt[1]=0xe809fc38;assert(!call(31,prompt,2,result));assert(!call(33,prompt,1,result));
    put(0xa00,arena+0xa80);put(0xa90,classes[0]);put(0xa18,355u);
    put(0xa14,0xc0381474u);assert(call(6,requestArgs,2,result)&&result==UINT64_MAX);
    for(uint32_t key:{0xc791951bu,0xaf278d96u,0x4e3a9bafu,0x1788b774u}){
        put(0xa14,key);assert(!call(6,requestArgs,2,result));
    }
    health=.94f;step();step();
    assert(call(37,&keyStation,1,result)&&result==1);
    assert(call(19,blockedOffer,2,result)&&!result);
    shopActive=false;step();assert(!call(37,&keyStation,1,result));
    assert(!call(19,blockedOffer,2,result));
    shopActive=true;step();
    puts("PASS  station service denied at moderate and minor damage, scoped prompts, fuel, VIN and registration unchanged");
    uint64_t garageArgs[]={0x598ef90au,0,0,0,0};
    plateTest=true;
    auto advance=[&](int n){while(n--)step();};
    auto visit=[&](float h,int cash){
        padButtons=0;keyEnter=false;balance=cash;health=h;seated=true;stationary=true;
        shopActive=false;step();shopActive=true;advance(2);
        screen.clear();messages.clear();
        assert(call(19,garageArgs,2,result)&&result==0);
        assert(call(20,garageArgs,5,result)&&result==0);
        assert(call(21,garageArgs,3,result)&&result==0);
        put(0xa14,0x598ef90au);assert(call(6,requestArgs,2,result)&&result==UINT64_MAX);
        advance(3);says("GarageV7 lower-left quote drawn");
        assert(screen.find("GARAGE")!=std::string::npos);
    };
    visit(.3215f,50000);says("tier=severe quote=2550");assert(screen.find("$2,550")!=std::string::npos);
    advance(80);screen.clear();step();
    assert(screen.find("$2,550")!=std::string::npos);
    assert(call(6,requestArgs,2,result)&&result==UINT64_MAX&&!garageDebits);
    puts("PASS  idle for 40 seconds at the shop retains the quote and stock purchase guard");
    for(auto size:{std::pair{1280u,720u},std::pair{3440u,1440u},std::pair{1440u,1080u},std::pair{1920u,1080u}}){
        viewportW=size.first;viewportH=size.second;
        unsigned was=docked;step();assert(docked==was+1&&dimmed==docked);
    }
    puts("PASS  docked repair modal with full backdrop at 720p, 4:3, ultrawide and 1080p");
    {
        static int created=0,freed=0,drawn=0;
        h.draw2d.create_texture_memory=[](uintptr_t,const uint8_t* bytes,size_t len)->int32_t{
            assert(len==56+610*214*4&&bytes[0]=='B'&&bytes[1]=='M');
            int32_t height=0;std::memcpy(&height,bytes+22,sizeof height);
            assert(height==-214&&bytes[56]==0x62&&bytes[59]==255);
            assert(created==freed);return ++created;
        };
        h.draw2d.release_texture=[](uintptr_t,int32_t id){
            assert(id==created&&freed<created);++freed;return true;
        };
        h.draw2d.draw_image=[](uintptr_t,int32_t id,float x,float y,float w,float ht,float a){
            assert(id==created&&a==1&&x==0&&y>0&&std::abs(y+ht-viewportH)<.01f);
            assert(w>=viewportH*.55f&&w<=viewportW&&y<viewportH*.78f);
            ++drawn;
        };
        for(auto size:{std::pair{1280u,720u},std::pair{3440u,1440u},std::pair{1440u,1080u},std::pair{1920u,1080u}}){
            viewportW=size.first;viewportH=size.second;step();
        }
        assert(created==1&&!freed&&drawn==4);
        h.draw2d.create_texture_memory=nullptr;h.draw2d.draw_image=nullptr;
        puts("PASS  game-style repair texture painted once and reused across stable frames");
    }
    uint64_t txtArgs[]={0,0x2e3f7351,0},txt=arena+0x960;
    auto localized=[&](){watch[29].post(29,watch[29].hash,txtArgs,3,&txt);};
    for(unsigned slot:{44u,45u}){
        assert(!call(46,nullptr,0,result));
        uint64_t insert[]={arena+0x980,1,1,1,1,UINT32_MAX};
        unsigned n=slot==44?5:6;insert[n-1]=UINT32_MAX;
        localized();assert(!call(slot,insert,n,result));
        insert[0]=txt;assert(call(slot,insert,n,result)&&insert[n-3]==1);
        uint64_t stateArgs[]={1,1};
        assert(call(51,stateArgs,2,result));
        stateArgs[1]=0;assert(!call(51,stateArgs,2,result));
        assert(!call(47,nullptr,0,result));stateArgs[1]=1;
        assert(!call(51,stateArgs,2,result));
        txtArgs[1]=0x45080836;localized();assert(!call(slot,insert,n,result));txtArgs[1]=0x598ef90a;
        localized();step();assert(!call(slot,insert,n,result));
    }
    assert(greyRows==2);
    puts("PASS  only matching Repair HUD rows greyed, subtext variant, Respray, closing, stale handle and unrelated states");
    auto oldGlyphs=plateGlyphs;plateGlyphs=0;advance(2);
    says("PlateV1 stage=driving text=same glyphs=blank");
    plateGlyphs=oldGlyphs;advance(2);
    assert(screen.find("A / Cross   Review")!=std::string::npos&&blockedPad&&blockedPad==blockedEnter);
    assert(blockedDown==blockedPad&&blockedTabSwitch==blockedPad);
    auto review=[&](){
        padButtons=PENGVIN_PAD_A;step();padButtons=0;step();
        assert(screen.find("CONFIRM PAYMENT")!=std::string::npos);
    };
    auto pay=[&](){review();padButtons=PENGVIN_PAD_A;step();padButtons=0;};
    auto keyboardPay=[&](){keyEnter=true;step();keyEnter=false;step();keyEnter=true;step();keyEnter=false;};
    padButtons=PENGVIN_PAD_A;advance(8);padButtons=PENGVIN_PAD_B;advance(3);
    assert(blockedCancel==3);
    padButtons=PENGVIN_PAD_A;advance(6);
    padButtons=0;step();padButtons=PENGVIN_PAD_B;step();assert(blockedCancel==3);
    assert(!garageDebits&&balance==50000&&health==.3215f);
    visit(.94f,50000);keyEnter=true;advance(15);assert(!garageDebits&&screen.find("Enter   Pay")!=std::string::npos);
    visit(.94f,50000);padButtons=PENGVIN_PAD_A;keyEnter=true;advance(4);assert(!garageDebits);
    visit(.94f,50000);padButtons=PENGVIN_PAD_LEFT_THUMB|PENGVIN_PAD_RIGHT_THUMB;advance(5);assert(!garageDebits);
    visit(.94f,190);keyboardPay();advance(5);assert(!garageDebits&&balance==190);
    visit(.76f,50000);review();stationary=false;padButtons=PENGVIN_PAD_A;advance(5);assert(!garageDebits);
    visit(.76f,50000);review();windowActive=false;advance(4);windowActive=true;assert(!garageDebits);
    visit(.76f,50000);review();++carId;advance(4);--carId;assert(!garageDebits);
    visit(.76f,50000);review();health=.4f;advance(4);assert(!garageDebits);
    visit(.76f,50000);review();saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);advance(5);assert(!garageDebits);
    puts("PASS  normal confirm with separate review and release, no leaked input, no held, simultaneous or canceled payment");
    visit(.3215f,2550);logOn=false;pay();padButtons=PENGVIN_PAD_A;advance(3);
    assert(balance==0&&garageDebits==1&&garageFixes==1&&health==1.f&&!garageRefunds);
    says("quote=2550 booked=2550 fixed=1 refund=0 observed_change=2550");
    assert(noticesShown.find("Repaired | $2,550 from BuckMe\n")!=std::string::npos);
    says("PlateV1 stage=garage-after text=same glyphs=same");
    assert(call(6,requestArgs,2,result)&&result==UINT64_MAX);
    visit(.94f,191);garageDeclined=true;keyboardPay();advance(4);garageDeclined=false;
    assert(balance==191&&garageDebits==2&&garageFixes==1&&health==.94f);
    visit(.76f,50000);garageFailed=true;keyboardPay();advance(10);
    assert(garageDebits==3&&garageRefunds==1&&garageFixes==2&&balance==50000);
    garageFailed=false;garagePartial=true;
    visit(.94f,50000);keyboardPay();advance(5);assert(garageFixes==3&&balance==49809&&health==1.f&&garageRefunds==1);
    garagePartial=false;
    visit(.94f,50000);padButtons=PENGVIN_PAD_B;step();padButtons=0;advance(5);
    keyEnter=true;assert(call(19,garageArgs,2,result));advance(9);assert(balance==50000&&garageDebits==4);
    visit(.76f,50000);garageFailed=delayBooking=delayRefund=true;pay();advance(3);
    assert(delayedBooking==638&&balance==50000&&garageRefunds==1);
    balance-=delayedBooking;delayedBooking=0;advance(7);
    assert(garageDebits==5&&garageRefunds==2&&balance==49362);
    says("refund requested");assert(messages.find("returned to BuckMe")==std::string::npos);
    balance+=638;advance(2);says("$638 returned to BuckMe");assert(garageRefunds==2);
    delayBooking=delayRefund=garageFailed=false;
    // 0.15.0 charged 3825, then refunded before the next health sample.
    visit(.8349f,50000);delayRepair=true;pay();step();
    assert(health==.8349f&&balance==49362&&garageRefunds==2);
    health=1;auto originalPlate=plateBytes;plateBytes=0;step();step();advance(4);
    says("PlateV1 stage=garage-after text=blank glyphs=same");assert(plateBytes==0);plateBytes=originalPlate;
    says("quote=638 booked=638 fixed=1 refund=0 observed_change=638");
    assert(balance==49362&&garageDebits==6&&garageRefunds==2&&garageFixes==5);
    delayRepair=false;
    visit(.76f,50000);garageFailed=true;pay();++carId;advance(18);--carId;
    says("settlement unconfirmed");assert(garageRefunds==2);
    garageFailed=false;
    visit(.76f,50000);pay();balance+=1;advance(4);says("unexpected debit balance");assert(garageRefunds==2);
    // Chapter 1 requires a recognized paid confirmation after a normal
    // lookup. Free, out-of-range and tutorial traffic pass through as-is.
    shopActive=false;step();shopActive=true;atCoastal=true;chapterHash=0x73c7b48e;
    auto beforeDebits=garageDebits,beforeFixed=garageFixes;
    health=.76f;value=26000;balance=6502;pocket=525;keyEnter=false;padButtons=0;
    advance(3);auto beforeReads=bankReads;
    auto nativePrompt=[&](uint32_t label){txtArgs[1]=label;localized();};
    screen.clear();messages.clear();result=42;
    assert(!call(19,garageArgs,2,result)&&result==42);
    nativePrompt(0x2e685953);step();assert(screen.find("GARAGE")==std::string::npos);
    txtArgs[0]=0xfa0954f4;
    nativePrompt(0xaa3e13a8);
    nativePrompt(0x2e685953);
    put(0xa14,0x598ef90au);assert(!call(6,requestArgs,2,result));
    assert(!call(37,garageArgs,1,result));
    assert(!call(20,garageArgs,5,result)&&!call(21,garageArgs,3,result));
    keyEnter=true;advance(3);keyEnter=false;advance(6);
    assert(pocket==525&&balance==6502&&bankReads==beforeReads&&garageDebits==beforeDebits&&garageFixes==beforeFixed);
    assert(screen.find("GARAGE")==std::string::npos&&!pocketDebits);
    storyBusy=true;nativePrompt(0x2e685953);assert(!call(19,garageArgs,2,result));
    storyBusy=false;atCoastal=false;advance(4);
    assert(!call(19,garageArgs,2,result));nativePrompt(0x2e685953);advance(4);
    assert(!call(6,requestArgs,2,result)&&screen.find("GARAGE")==std::string::npos);
    atCoastal=true;assert(!call(19,garageArgs,2,result));
    cb.tick(0,111,.5,false);
    nativePrompt(0x2e685953);
    assert(!call(6,requestArgs,2,result));
    advance(3);
    assert(!call(19,garageArgs,2,result));nativePrompt(0x2e685953);
    advance(4);review();
    nativePrompt(0xaa3e13a8);
    auto priorBlocks=blockedPad;
    padButtons=PENGVIN_PAD_A;step();padButtons=0;
    assert(blockedPad==priorBlocks&&!call(6,requestArgs,2,result));
    assert(pocket==525&&balance==6502&&!pocketDebits&&bankReads==beforeReads&&garageFixes==beforeFixed);
    advance(8);
    assert(!call(19,garageArgs,2,result));nativePrompt(0x2e685953);
    advance(4);assert(call(6,requestArgs,2,result));
    assert(screen.find("Chapter 1")!=std::string::npos&&screen.find("Pocket cash  $325")!=std::string::npos);
    pay();advance(4);assert(pocket==200&&balance==6502&&bankReads==beforeReads&&garageDebits==beforeDebits&&garageFixes==beforeFixed+1);
    says("quote=325 booked=325 fixed=1 refund=0 observed_change=325");
    assert(screen.find("Leave garage")!=std::string::npos);
    cb.tick(0,111,.5,false);
    advance(8);assert(call(6,requestArgs,2,result)&&call(37,garageArgs,1,result));
    assert(pocket==200&&pocketDebits==1&&garageFixes==beforeFixed+1);
    padButtons=PENGVIN_PAD_B;step();padButtons=0;advance(5);
    assert(!call(6,requestArgs,2,result));
    health=.76f;screen.clear();advance(5);assert(!call(19,garageArgs,2,result));nativePrompt(0x2e685953);advance(4);
    keyboardPay();advance(4);assert(pocket==200&&pocketDebits==1&&bankReads==beforeReads);
    assert(screen.find("$125 short")!=std::string::npos);
    puts("PASS  Joey free repair and paid review interruption, retained paid guard, cash only, 50% off, limited wallet");
    // Keep the same shop, vehicle value and moderate condition. The
    // Chapter 1 rate must expire even if the player never changes garages.
    chapterHash=0x12345678;
    visit(.76f,6502);nativePrompt(0x2e685953);advance(2);
    assert(atCoastal&&value==26000&&screen.find("Chapter 1")==std::string::npos);
    assert(screen.find("$650")!=std::string::npos&&screen.find("BuckMe")!=std::string::npos);
    visit(.95f,6502);nativePrompt(0x2e685953);advance(2);
    assert(screen.find("$195")!=std::string::npos&&screen.find("Chapter 1")==std::string::npos);
    assert(garageDebits==beforeDebits&&pocketDebits==1&&pocket==200);
    puts("PASS  Coastal Auto Care loses the discount after Chapter 1, $325 becomes $650 and minor damage costs $195");
    atCoastal=false;value=25500;
    visit(.76f,500);assert(screen.find("BuckMe $500  +  Cash $138")!=std::string::npos);
    review();balance=550;advance(2);padButtons=PENGVIN_PAD_A;step();padButtons=0;advance(2);
    assert(pocket==200&&pocketDebits==1&&garageDebits==beforeDebits);
    visit(.76f,500);nativePrompt(0x2e685953);pay();advance(4);
    assert(balance==0&&pocket==62&&pocketDebits==2&&garageDebits==beforeDebits+1);
    assert(screen.find("Leave garage")!=std::string::npos&&screen.find("$638 paid with BuckMe and cash")!=std::string::npos);
    advance(6);assert(call(6,requestArgs,2,result)&&call(37,garageArgs,1,result));
    padButtons=PENGVIN_PAD_B;step();padButtons=0;advance(5);
    assert(!call(6,requestArgs,2,result));
    puts("PASS  later paid prompt stays covered through split payment, receipt and Back");
    pocket=1000;visit(.76f,500);garageDeclined=true;pay();advance(4);garageDeclined=false;
    assert(balance==500&&pocket==1000&&pocketDebits==3&&pocketRefunds==1&&health==.76f);
    visit(.76f,500);garageFailed=true;pay();advance(12);garageFailed=false;
    assert(balance==500&&pocket==1000&&pocketDebits==4&&pocketRefunds==2&&garageRefunds==3);
    visit(.94f,0);pay();advance(4);assert(balance==0&&pocket==809);
    puts("PASS  later chapters bank first, split review reset, refusal rollback and two-source refund, empty bank cash payment");
    pocket=1000;visit(.76f,500);
    auto oldBankDebits=garageDebits,oldCashDebits=pocketDebits,oldCashRefunds=pocketRefunds,oldFixes=garageFixes;
    malformedBankDebit=true;pay();advance(5);malformedBankDebit=false;
    assert(balance==0&&pocket==1000&&garageDebits==oldBankDebits+1&&pocketDebits==oldCashDebits+1&&
           pocketRefunds==oldCashRefunds+1&&garageFixes==oldFixes);
    assert(call(6,requestArgs,2,result));
    keyboardPay();advance(10);
    assert(garageDebits==oldBankDebits+1&&pocketDebits==oldCashDebits+1&&garageFixes==oldFixes);
    saves.on_read(0,PENGVIN_UTF8_LIT("SARC0015"),&story);
    advance(3);
    visit(.76f,500);
    malformedCashDebit=true;pay();advance(5);malformedCashDebit=false;
    assert(balance==500&&pocket==862&&garageDebits==oldBankDebits+1&&pocketDebits==oldCashDebits+2&&
           pocketRefunds==oldCashRefunds+1&&garageFixes==oldFixes);
    assert(call(6,requestArgs,2,result));
    keyboardPay();advance(10);
    assert(garageDebits==oldBankDebits+1&&pocketDebits==oldCashDebits+2&&garageFixes==oldFixes);
    pocket=0;
    puts("PASS  malformed bank and cash debit results after writes block repeat payment and repair");
    keyEnter=false;logOn=true;shopActive=false;step();
    assert(!call(19,garageArgs,2,result)&&!call(6,requestArgs,2,result));
    shopActive=true;garageMode=plateTest=false;balance=50000;
    puts("PASS  Pay n Spray Granger $638 and $2550, single debit, late repair and refund, plate comparison, motion, driver, tier, save, funds, refusal, unexpected balance and opt-out");
}
