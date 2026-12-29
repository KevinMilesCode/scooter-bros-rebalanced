    // The dealership uses a screen-printed postcard across the catalog.
    // Its scenery is cached once. The heading and copy follow the current row.
    static constexpr Pixel paper=0xf5f7f6, dark=0x112638, bodyInk=0x41586b,
        ruleInk=0xd5dfdf, teal=0x006f70, lagoon=0x00a29f, lemon=0xffdd82;
    static constexpr int bannerWidth=screenRight-hero,bannerHeight=115;

    void palm(double x,double y,double size,double bend,Pixel leaf){
        cairo_save(c);
        cairo_translate(c,x,y);cairo_scale(c,size,size);
        color(leaf);
        point(-4,0);curve(-2,-27,bend-3,-61,bend-1,-86);
        line(bend+1,-86);curve(bend-1,-51,6,-24,4,0);close();
        cairo_translate(c,bend,-85);
        for(int j=0;j<10;++j){
            cairo_save(c);
            const double angles[]={-.89,-.49,-.12,.25,.76,-1.25,-.72,-.32,.09,.53};
            const double length[]={27,39,48,43,28,22,36,41,35,29};
            if(j>=5)cairo_scale(c,-1,1);
            cairo_rotate(c,angles[j]);cairo_scale(c,length[j]/40,1);
            point(0,0);curve(9,-13,31,-12,41,8);
            line(33,2);line(30,-3);line(31,1);line(25,-2);
            line(23,-6);line(23,-2);line(20,-3);line(18,-7);line(18,-3);
            line(12,-3);line(10,-6);line(10,-2);curve(7,-2,4,-1,0,1);close();
            cairo_restore(c);
        }
        cairo_restore(c);
    }
    void printCoast(int style){
        constexpr int w=bannerWidth,h=bannerHeight;
        const bool dusk=style==1,dawn=style==2;
        const Pixel sky=dusk?0x593670:dawn?0xf89372:0x65d4da;
        const Pixel clouds=dusk?0xff849d:dawn?0xffe1a3:0xffc498;
        gradient(0,0,w,h,sky,clouds);
        glow(562,67,135,dusk?0xff6278:0xffba82,.90);
        for(int i=0;i<9;++i){
            const int sy=11+(i?37+8*(i-1):0);
            cairo_save(c);clip(503,sy,120,i?7-i*.43:36);
            color(0xffefb3);oval(562,68,57,57);cairo_fill(c);cairo_restore(c);
        }
        // Low islands, high rises, a causeway and a sliver of reflected sky.
        for(int i=0;i<34;++i){
            const int x=356+i*13,level=8+(i*11)%17+(i*i*13)%21;
            const int tower=(i==8||i==21||i==23)?28:0;
            const int y=95-level-tower;
            box(x,y,11+(i*5)%7,95-y,dusk?0x8a4777:dawn?0xaf6a59:0x528b9c);
            if(tower){box(x+2,y-4,9,5,dusk?0x8a4777:dawn?0xaf6a59:0x528b9c);box(x+3,y-10,1,7,dusk?0x8a4777:dawn?0xaf6a59:0x528b9c);}
        }
        for(int i=0;i<14;++i){
            const int x=364+i*29,y=91-9-(i*23)%22-(i>8?(i*5)%25:0);
            box(x,y,23,96-y,dusk?0x452954:dawn?0x6a404a:0x245471);box(x+15,y,8,96-y,dusk?0x6c3972:dawn?0x884852:0x397791);
            for(int j=y+4;j<91;j+=5)box(x+2,j,11,1,dusk?0xff9b7c:dawn?0xe8936b:0x5e9aab);
        }
        box(0,93,w,22,0x14596c);
        for(int i=0;i<17;++i)box(507+(i*37)%125,94+i*1.2,3+i%5*6,1,0x80c6c2);
        color(0x102e46);
        point(394,92);curve(481,92,523,63,580,78);curve(646,95,648,93,771,94);
        line(771,100);curve(648,100,635,98,580,84);curve(522,69,481,98,394,98);close();
        for(int i=0;i<8;++i)box(470+i*26,89-(i>1&&i<5?8:1),4,14,0x102e46);
        auto* ocean=cairo_pattern_create_linear(291,0,534,0);
        stop(ocean,0,dusk?0x231b42:dawn?0x402034:0x062c43);stop(ocean,.45,dusk?0x382557:dawn?0x62233d:0x07354b,.91);stop(ocean,1,0x0c526b,0);
        cairo_set_source(c,ocean);cairo_rectangle(c,0,0,w,h);cairo_fill(c);cairo_pattern_destroy(ocean);
        palm(749,140,1.24,-22,0x0b2b41);palm(652,127,.70,23,0x0b2b41);
        palm(633,126,.52,-13,0x0b2b41);palm(415,131,.68,14,0x092c40);
        color(0x092c40);point(574,115);curve(662,112,689,100,765,102);line(765,115);close();
        for(int i=0;i<3;++i){
            const int x=461+i*17,y=22+(i==1?-5:i*2);
            point(x,y);curve(x+3,y-2,x+5,y,x+6,y+1);curve(x+7,y-1,x+10,y-2,x+13,y-1);
            line(x+6,y+3);close();
        }
    }
    static const char* pitch(const char* name){
        struct Line{const char *category,*copy;};
        static constexpr Line ads[]={
            {"Compacts","Fits in spaces the city calls parking."},
            {"Coupes","Make your back seat somebody else’s problem."},
            {"Motorcycles","Traffic is a four-wheel problem."},
            {"Muscle","The neighbors will know you made it."},
            {"Pickups","For that one time you moved a couch."},
            {"SUVs","Conquer the school pickup line."},
            {"Sedans","A respectable alibi on four wheels."},
            {"Sports Cars","For the long way home from court."},
            {"Supercars","Money talks. These scream."},
            {"Vans","Your business is your business."},
            {"Luxury","Let the valet tell his friends."},
            {"Classic","Smells like the good old days. And gas."},
            {"Standard","Get there without making the news."},
            {"Sport","Run late. Arrive early."},
            {"Modern","Your driveway needed a raise."},
            {"City","Built for the Vice City parking lottery."},
            {"Off-Road","Go where the tow trucks won’t."},
            {"Heavy Duty","You’re everyone’s favorite moving company."},
            {"Cargo","We won’t ask what’s in the back."},
            {"Passenger","Split the gas. Keep the change."},
            {"Cruisers","Ride into the sunset. Bring bug spray."},
            {"Dirt and Dual-Sport","Get out of town. Literally."},
            {"Scooters","Two wheels. Half a parking ticket."},
            {"Street and Sport","The express lane is wherever you fit."}
        };
        for(auto& ad:ads)if(name&&!std::strcmp(ad.category,name))return ad.copy;
        return strap;
    }
    void ad(const char* title){
        struct Poster {
            surface* image=cairo_image_surface_create(0,bannerWidth,bannerHeight);
            Poster(int style){auto* cr=cairo_create(image);Page(cr).printCoast(style);cairo_destroy(cr);}
            ~Poster(){cairo_surface_destroy(image);}
        };
        static const Poster daylight(0),dusk(1),dawn(2);
        const char* night[]={"Luxury","Supercars","Sports Cars","Modern","Coupes","Street and Sport"};
        const char* morning[]={"Pickups","Motorcycles","Heavy Duty","Classic","Muscle","Dirt and Dual-Sport","Off-Road","Cargo"};
        auto match=[&](const auto& options){
            for(auto k:options)if(title&&!std::strcmp(k,title))return true;
            return false;
        };
        const auto& poster=match(night)?dusk:match(morning)?dawn:daylight;
        cairo_save(c);clip(hero,photoY,bannerWidth,bannerHeight);
        cairo_set_source_surface(c,poster.image,hero,photoY);cairo_paint(c);
        cairo_restore(c);
        // Slanted display lettering shares the lean of the Carma wordmark.
        cairo_save(c);cairo_translate(c,hero+25,photoY+57);
        const Matrix lean{1,0,-.16,1,0,0};cairo_transform(c,&lean);
        text(title,0,0,47,ink,351,fromLeft,true,true,28);
        cairo_restore(c);
        text(pitch(title),hero+25,photoY+89,18,match(morning)?0xffe4b6:match(night)?0xffcce4:0xaffff1,372,fromLeft,true,false,14);
    }
    void masthead(const View& v){
        gradient(0,0,width,100,0x061e32,0x103953,true);
        box(0,99,width,4,cyan);
        emblem(43,16,66);wordmark(110,33,139);
        text(strap,112,78,15,mist,293);
        if(v.accountReady){
            constexpr int x=470,track=318;
            const bool active=v.spend>=carma::threshold;
            const unsigned progress=unsigned(std::min(v.spend,carma::threshold));
            // Two intertwined rings represent the account shared by both drivers.
            ring(x+7,32,6,6,0,2,lemon);ring(x+15,32,6,6,0,2,lemon);
            spaced("CARMA PREMIUM",x+30,37,13,1.85,lemon);
            char label[72];
            if(active)std::snprintf(label,sizeof label,"%d%% off  ·  Rare models unlocked",carma::discount);
            else std::snprintf(label,sizeof label,"Shared  ·  %s / $1,000,000",Dollars(progress).s);
            text(label,x,65,17,ink,track,fromLeft,true);
            box(x,77,track,4,0x496677,2);
            if(progress)box(x,77,std::max(4.,double(progress)*track/carma::threshold),4,lemon,2);
        }
        spaced("BUCKME BALANCE",screenRight,37,13,2,mist,true);
        text(v.balance<0?"Offline":Dollars(unsigned(v.balance)).s,screenRight,74,29,ink,255,fromRight,true,true);
        box(0,103,width,40,0xe1edec);
        color(teal);point(48,122);line(57,114);line(66,122);line(64,122);
        line(64,130);line(59,130);line(59,125);line(55,125);line(55,130);line(50,130);line(50,122);close();
        text(v.trail,77,129,16,dark,805,fromLeft,true);
        char spaces[60];
        if(v.spaces<0)std::snprintf(spaces,sizeof spaces,"Checking your garages…");
        else if(v.spaces==0)std::snprintf(spaces,sizeof spaces,"No open bays");
        else std::snprintf(spaces,sizeof spaces,"%d open %s",v.spaces,v.spaces==1?"bay":"bays");
        char region[100];std::snprintf(region,sizeof region,"Leonida    /    %s",spaces);
        font(16,true);
        double x=screenRight-advance(region)-17;
        color(teal);oval(x,120,6.4,6.4);cairo_fill(c);
        point(x-5.8,122);line(x,132);line(x+5.8,122);close();
        color(0xe1edec);oval(x,120,2.5,2.5);cairo_fill(c);
        text(region,screenRight,129,16,teal,335,fromRight,true);
    }
    void silhouette(int x,int y,unsigned type,Pixel tone,Pixel cut){
        cairo_save(c);
        cairo_translate(c,x,y);cairo_scale(c,.94,.94);
        color(tone);
        if(type==10){
            point(11,-10);line(35,-10);line(35,2);line(26,11);line(11,11);close();
            box(15,-5,15,2,cut);box(15,0,11,2,cut);
            cairo_restore(c);return;
        }
        const bool bike=type==2;
        const int span=type==0?37:45,axle=bike?6:8,rear=span-axle;
        if(bike){
            ring(7,5,6,6,0,2.7,tone);ring(38,5,6,6,0,2.7,tone);
            point(6,5);line(14,-2);line(6,-6);line(18,-5);curve(22,-11,33,-10,34,-6);
            line(30,-4);line(25,6);close();
            point(27,-12);line(32,-12);line(39,5);
            cairo_set_line_width(c,2.5);cairo_stroke(c);
        }else{
            const bool tall=type==0||type==4||type==5||type==9;
            const int roof=type==9?-12:tall?-9:type>=7?-4:-7;
            const int end=type==0?20:type==4?27:type==9?31:type==5?28:26;
            point(0,6);line(0,0);
            if(type==4){line(1,-3);line(17,-3);line(17,roof);line(end,roof);}
            else if(tall){line(3,roof+1);line(8,roof);line(end,roof);}
            else{line(1,-2);line(type==6?8:4,-2);line(type==6?14:16,roof);line(end,roof);}
            line(end+9,-1);line(span-3,0);line(span,3);line(span,6);close();
            color(cut);point(end-5,roof+1.5);line(end,roof+1.5);line(end+6,-1);line(end-5,-1);close();
            if(type!=4&&type!=9&&type!=8){
                point(end-7,roof+1.5);line(tall?6:16,roof+1.5);line(tall?5:11,-1);line(end-7,-1);close();
            }
            for(int a:{axle,rear}){
                color(cut);oval(a,6,5.6,5.6);cairo_fill(c);
                ring(a,6,2.8,2.8,0,2.7,tone);
            }
        }
        cairo_restore(c);
    }
    unsigned rows(const View& v){return v.top<v.count?std::min(7u,v.count-v.top):0u;}
    void browse(const View& v){
        const auto shown=rows(v);
        const bool categories=!std::strcmp(v.heading,"Shop by type");
        constexpr int edge=side+31;
        text(v.heading,screenLeft,194,33,dark,edge-screenLeft-64,fromLeft,true,true,21);
        if(shown&&v.count>7){
            char n[32];
            std::snprintf(n,sizeof n,"%u / %u",v.top+std::min(v.selected,shown-1)+1,v.count);
            text(n,edge,193,14,bodyInk,62,fromRight,true,false,12);
        }
        box(screenLeft,210,edge-screenLeft,2,dark);
        for(unsigned i=0;i<shown;++i){
            const bool current=i==v.selected;
            const int y=listY+i*rowHeight;
            const auto* value=v.values[i];
            if(current){
                color(teal);
                point(screenLeft,y);line(edge,y);line(edge+10,y+25);line(edge,y+50);
                line(screenLeft,y+50);close();
            }else box(screenLeft,y+50,edge-screenLeft,1,ruleInk);
            const int valueX=edge-18,labelX=screenLeft+(categories?72:13);
            if(categories){
                constexpr unsigned shapes[]={0,1,2,3,4,6,7,8,5,9,10};
                const auto index=v.top+i;
                silhouette(screenLeft+13,y+24,index<std::size(shapes)?shapes[index]:10,
                           current?ink:bodyInk,current?teal:paper);
            }
            double labelWidth=valueX-labelX;
            if(has(value)){
                font(17,true);labelWidth-=12+std::min(161.,advance(value));
                text(value,valueX,y+31,17,current?ink:teal,161,fromRight,true);
            }
            text(v.labels[i],labelX,y+32,20,current?ink:dark,labelWidth,fromLeft,current,false,15);
        }
        if(shown&&shown<=4&&(v.features||v.listing))promo(v);
        if(v.count>7){
            constexpr int position=edge+18,track=7*rowHeight-4;
            box(position,listY,3,track,ruleInk,1.5);
            const double thumb=std::max(26.,track*7./v.count);
            const double progress=double(std::min(v.top,v.count-7))/(v.count-7);
            box(position,listY+(track-thumb)*progress,3,thumb,teal,1.5);
        }
    }
    void promo(const View& v){
        constexpr int x=screenLeft,y=484,w=side+31-x,h=140;
        const bool title=v.listing;
        const Pixel fg=title?0x135154:0x402139,accent=title?0x0d807a:0x8d373a;
        cairo_save(c);clip(x,y,w,h);
        gradient(x,y,w,h,title?0xd5f5e8:0xffedd1,title?0x7fe6de:0xffbc8c,true);
        // A print ad fills the unused space below a short filter list.
        for(int i=-5;i<4;++i){
            tint(fg,.06);point(300+i*17,643);line(415+i*17,484);
            line(420+i*17,484);line(305+i*17,643);close();
        }
        spaced(title?"CARMA GUARANTEE":"BUCKME ACCEPTED",x+17,y+28,12,1.7,accent);
        text(title?"A clean title.":"Bad credit?",x+17,y+67,28,fg,226,fromLeft,true,true);
        text(title?"Even if your record":"We won’t check.",x+17,y+98,17,fg,215,fromLeft,true);
        text(title?"could use some work.":"You pay in full.",x+17,y+119,17,fg,215,fromLeft,true);
        cairo_translate(c,x+306,y+75);cairo_rotate(c,title?-.16:.15);
        if(title){
            box(-53,-31,106,62,fg,8);box(-50,-28,100,56,0xfcffef,6);
            box(-46,-25,92,5,accent);box(-46,19,92,5,accent);
            text("LEONIDA",0,-8,10,accent,80,centered,true);
            text("L3G1T",0,15,22,fg,82,centered,true,true);
            for(int i:{-41,41}){color(fg);oval(i,2,2,2);cairo_fill(c);}
        }else{
            box(-54,-33,110,68,fg,8);box(-54,-20,110,11,0xa5584c);
            box(-42,1,18,14,lemon,3);
            for(int i=0;i<4;++i)box(-42+i*22,22,17,3,0xffc882,1.5);
            text("BuckMe",44,14,14,ink,64,fromRight,true,true);
        }
        cairo_restore(c);
    }

    void receipt(const View& v){
        constexpr int x=screenLeft,w=376;
        const bool paid=v.receipt==Receipt::paid,credit=v.receipt==Receipt::credited,done=paid||credit;
        const Pixel accent=v.receipt==Receipt::attention?0x9a3d24:teal;
        box(x,photoY,w,444,0xffffff);
        for(int i=0;i<47;++i){
            color(0xffffff);point(x+8*i,601);line(x+8*i+8,601);line(x+8*i+4,606);close();
        }
        box(x,photoY,w,5,accent);
        if(done){
            color(accent);oval(x+38,202,18,18);cairo_fill(c);
            color(ink);cairo_set_line_width(c,3);point(x+30,202);line(x+36,208);line(x+46,196);cairo_stroke(c);
        }
        text(paid?"It’s yours!":credit?"Buyback paid":v.heading,x+(done?68:22),212,30,accent,w-92,fromLeft,true,true);
        const auto divider=[&](int y){
            for(int i=x+22;i<x+w-23;i+=10)box(i,y,6,1,ruleInk);
        };
        divider(236);
        for(int i=0;i<2;++i){
            const int y=276+43*i;
            text(v.labels[i],x+22,y,17,bodyInk,175);
            text(v.values[i],x+w-22,y,20,dark,142,fromRight,true);
        }
        divider(344);
        spaced(v.finish>=0?"YOUR GARAGE":"VEHICLE",x+22,383,13,1.6,bodyInk);
        text(v.labels[2],x+22,417,22,dark,w-44,fromLeft,true);
        text(v.values[2],x+22,449,22,teal,w-44,fromLeft,true);
        divider(472);
        if(done){
            spaced(paid?"PAID IN FULL":"FUNDS RECEIVED",x+22,512,13,1.6,teal);
            text(paid?"Pick up at your garage or":"Your payment is in your",x+22,546,17,dark,w-44);
            text(paid?"request through Scooter Bros.":"BuckMe account.",x+22,571,17,dark,w-44);
        }else{
            text(v.alert?"Check the message below.":"Waiting for confirmation…",x+22,526,18,accent,w-44,fromLeft,true);
        }
    }
