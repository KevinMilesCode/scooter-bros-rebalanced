    void detail(const View& v){
        const auto& s=*v.specs;
        text(v.model,screenLeft,191,35,dark,382,fromLeft,true,true,22);
        text(v.category,screenLeft,224,18,teal,385,fromLeft,true);
        text(Dollars(unsigned(v.price)).s,screenLeft,290,51,dark,380,fromLeft,true,true);
        if(v.original){
            char label[80];
            std::snprintf(label,sizeof label,"Premium price incl. tax   /   List %s",Dollars(v.original).s);
            text(label,screenLeft,318,18,0x975010,382,fromLeft,true);
        }else text("Tax, clean title and paint included",screenLeft,318,18,bodyInk,382);
        constexpr int split=screenLeft+132,right=screenLeft+262;
        box(screenLeft,343,368,1,ruleInk);
        auto spec=[&](int x,int y,const char* title,const char* value){
            spaced(title,x,y,13,1.45,bodyInk);
            text(value,x,y+30,21,dark,119,fromLeft,true);
        };
        char gears[24],weight[32],rpm[32];
        std::snprintf(gears,sizeof gears,"%u-speed",s.gears);
        std::snprintf(weight,sizeof weight,"%s lb",Dollars(s.pounds).s+1);
        std::snprintf(rpm,sizeof rpm,"%s rpm",Dollars(s.rpm).s+1);
        char seats[18],stow[26];
        std::snprintf(seats,sizeof seats,"%u",s.seats);
        if(s.stow)std::snprintf(stow,sizeof stow,"%u slots",s.stow);
        else std::snprintf(stow,sizeof stow,"None");
        spec(screenLeft,378,"SEATS",seats);
        spec(split,378,"STOW SPACE",stow);
        spec(right,378,"DRIVE",s.drive);
        spec(screenLeft,449,"WEIGHT",weight);
        spec(split,449,"GEARBOX",gears);
        spec(right,449,s.electric?"POWER":"REDLINE",s.electric?"Electric":rpm);
        box(screenLeft,507,368,1,ruleInk);
        spaced("COST TO OWN",screenLeft,540,13,2.1,teal);
        auto cost=[&](int y,const char* title,int value){
            text(title,screenLeft,y,18,bodyInk,245);
            text(Dollars(unsigned(value)).s,screenLeft+368,y,20,dark,121,fromRight,true);
        };
        cost(575,"Minor garage repair",pricing::repairCost(pricing::Damage::cosmetic,v.original?v.original:v.price).value_or(0));
        cost(609,"Undamaged buyback",v.buyback);
    }
    void finishPicker(const View& v){
        const int y=605;
        const auto& choice=dealer::finishes[v.finish];
        spaced("BODY COLOR",hero,579,14,1.85,bodyInk);
        text(choice.name,hero,617,25,dark,255,fromLeft,true);
        constexpr int start=screenRight-459;
        for(int i=0;i<int(std::size(dealer::finishes));++i){
            const auto& paint=dealer::finishes[i];
            const int x=start+45*i;
            if(paint.item)box(x-15,y-15,30,30,paint.rgb,15);
            else{
                box(x-15,y-15,30,30,paper,15);
                text("?",x,y+7,20,teal,24,centered,true);
            }
            ring(x,y,15,15,0,1,dark,.45);
            if(i==v.finish)ring(x,y,20,20,0,2.6,teal);
        }
        text("‹",start-40,y+8,35,teal,26,centered,true);
        text("›",screenRight-12,y+8,35,teal,26,centered,true);
        if(v.photo.pixels)text("Sample photo",screenRight-15,photoY+28,15,deep,203,fromRight,true);
    }
    void orderSummary(const View& v){
        const auto tax=dealer::includedTax(v.price);
        constexpr int x=screenLeft,last=424,wide=last-x;
        text("Checkout",x,191,35,dark,wide,fromLeft,true,true);
        box(x,211,wide,1,ruleInk);
        auto lineItem=[&](int y,const char* label,const char* amount,unsigned index){
            const bool focus=v.selected==index;
            if(focus)box(x-8,y-25,3,32,teal,1);
            text(label,x,y,18,focus?dark:bodyInk,232,fromLeft,focus);
            text(amount,last,y,19,dark,139,fromRight,true);
        };
        lineItem(250,"Vehicle",Dollars(tax.vehicle).s,0);
        lineItem(291,"State sales tax  ·  6%",Dollars(tax.state).s,1);
        lineItem(331,"County surtax  ·  1%",Dollars(tax.county).s,2);
        text("County tax applies to the first $5,000.",x,358,15,bodyInk,wide);
        box(x,383,wide,1,ruleInk);
        text("Total due",x,427,24,dark,145,fromLeft,true);
        text(Dollars(v.price).s,last,428,34,teal,228,fromRight,true,true);
        text("BuckMe after payment",x,463,18,bodyInk,220);
        text(v.values[1],last,463,19,dark,151,fromRight,true);
        box(x,487,wide,1,ruleInk);
        if(v.selected==3)box(x-8,504,3,36,teal,1);
        text(v.labels[3],x,531,18,dark,wide-85,fromLeft,true);
        text(v.values[3],last,531,18,teal,79,fromRight,true);
        const bool pay=v.selected==4&&!v.alert;
        box(x,568,wide,54,pay?teal:ruleInk,9);
        char bill[64];std::snprintf(bill,sizeof bill,"Pay %s with BuckMe",Dollars(v.price).s);
        text(bill,x+wide*.5,602,21,pay?ink:bodyInk,wide-24,centered,true);
    }
