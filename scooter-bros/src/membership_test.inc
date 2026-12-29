{
    membershipMock=true;
    drivingMock=true;
    for(unsigned mode=0;mode<=10;++mode){
        saves.on_read(0,PENGVIN_UTF8_LIT("SARC0004"),&story);
        step();openList();
        messages.clear();noticesShown.clear();
        constexpr uint64_t planKey=0x5cbbfa518c5e82acULL;
        put(0x910,arena+0x980);put(0x990,planKey);put(0x998,0x66b04b32u);put(0x9f0,uint16_t(12));
        put(0xa40,planKey);put(0xa48,arena+0xa60);
        put(0xa60,base+0x630bc10);put(0xa68,uint16_t(1));put(0xa70,arena+0xa90);
        put(0xc00,arena+0xb00);put(0xb10,0x2051f5e3c2e1b958ULL);put(0xb18,0x2292d122u);put(0xb70,uint16_t(784));
        put(0xe00,arena+0xf00);put(0xf10,0x56363ce79c66fa4cULL);put(0xf18,0x0f7bfa74u);put(0xf70,uint16_t(24));
        for(unsigned off:{0xa90u,0xd08u,0xe08u}){
            put(off,mode==0?0u:1501931u);put(off+4,mode==0?0u:4060852u);put(off+8,mode==0?0u:mode==8?3u:2u);
        }
        const auto& observe=watch[52];
        uint64_t event[]={0,0,4,arena+0x900};
        auto loadPlan=[&](){assert(!observe.pre(52,observe.hash,event,4,nullptr));};
        premiumPaid=0;balance=50000;premiumRoom=mode==4?12499:25000;rejectCredit=mode==5;
        loadPlan();step();step();step();step();
        if(mode==0){says("no Premium purchase");assert(!premiumPaid);continue;}
        says("verified saved and active");says("state=7");
        assert(phoneVisible&&balance==50000&&word(0xd08)==1501931);
        if(mode==2)put(0xd10,3u);
        choose(mode==1?0x728e4b44:0x2550b557);
        if(mode!=1)assert(word(0x508)==0x728e4b44);
        if(mode==3)saves.on_read(0,PENGVIN_UTF8_LIT("SARC0005"),&story);
        if(mode==9)failWrite=writeCount+2;
        if(mode==10)put(0xe10,4u);
        if(mode==6)failWrite=writeCount+1;
        if(mode==7)replacement=false;
        put(8,0u);
        for(int j=0;j<8;j++)step();
        failWrite=0;replacement=true;
        if(mode==8){
            assert(!word(0xd08)&&!word(0xd0c)&&!word(0xd10)&&!word(0xe08)&&!word(0xe0c)&&!word(0xe10)&&balance==62500&&premiumPaid==1);
            says("delta=12500 verified");
            loadPlan();for(int j=0;j<8;j++)step();
            assert(premiumPaid==1&&balance==62500);
            assert(noticesShown=="Premium ended. $12,500 refunded to BuckMe.\n");
        }else assert(word(0xe08)==1501931&&word(0xd08)==1501931&&balance==50000&&premiumPaid==(mode==5));
        if(mode!=8)assert(noticesShown.find("Premium ended")==std::string::npos);
    }
    membershipMock=rejectCredit=false;
    saves.on_read(0,PENGVIN_UTF8_LIT("SARC0004"),&story);step();balance=50000;
    puts("PASS  Premium return, standard save, Back, changed plan, load boundary, bank limit, rejected credit, failed write, opt-out and single $12500 receipt");
}
