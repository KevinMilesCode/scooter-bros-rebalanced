    static constexpr int galleryWidth=screenRight-hero;
    void galleryPhoto(Photo photo,int x,int y,int w,int h){
        const bool valid=photo.pixels&&photo.w>0&&photo.h>0&&photo.w<=4096&&photo.h<=4096;
        if(valid){
            auto* source=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(photo.pixels),
                0,photo.w,photo.h,photo.w*4);
            if(!cairo_surface_status(source)){
                const double fit=std::min(double(w)/photo.w,double(h)/photo.h);
                const double cover=std::max(double(w)/photo.w,double(h)/photo.h);
                const bool closeCrop=cover<=fit*1.25;
                const double scale=closeCrop?cover:fit;
                const double picW=scale*photo.w,picH=scale*photo.h;
                const double left=x+(w-picW)*.5,top=y+(h-picH)*.5;
                if(!closeCrop)box(x,y,w,h,0x142b40);
                cairo_save(c);
                clip(x,y,w,h);clip(left,top,picW,picH);
                cairo_translate(c,left,top);cairo_scale(c,scale,scale);
                cairo_set_source_surface(c,source,0,0);
                cairo_pattern_set_extend(cairo_get_source(c),3); // CAIRO_EXTEND_PAD
                cairo_paint(c);cairo_restore(c);
                cairo_surface_destroy(source);
                return;
            }
            cairo_surface_destroy(source);
        }

        // The brand placeholder is deliberately distinct from a vehicle photo.
        cairo_save(c);
        clip(x,y,w,h);
        gradient(x,y,w,h,0x0d1f33,0x164052,true);
        const double centerX=x+w*.5,centerY=y+h*.46;
        glow(centerX,centerY,std::min(w,h)*.66,0x3cafd0,.17);
        ring(centerX,centerY,w*.39,h*.22,-.18,1,0x5bcbdf,.29);
        ring(centerX,centerY,w*.44,h*.25,-.18,1,0x409eb9,.19);
        const double mark=std::min(w*.26,h*.56);
        emblem(centerX-mark*.5,centerY-mark*.52,mark);
        shade(x,y,w,h,deep,.10,.35);
        cairo_restore(c);
    }

    void galleryPrice(int price,int x,int y,int limit,int size){
        if(price>0)text(Dollars(unsigned(price)).s,x,y,size,teal,limit,fromLeft,true,false,14);
        else text("Price unavailable",x,y,15,bodyInk,limit,fromLeft,false,false,14);
    }

    void galleryCard(const View& v,unsigned i,int x,int y,int w,int h,int imageH,bool compact){
        const int margin=compact?13:20;
        galleryPhoto(v.samples[i],x,y,w,imageH);
        box(x,y+imageH,w,h-imageH,0xffffff);
        if(!compact){
            color(teal);point(x,y);line(x+147,y);line(x+133,y+28);line(x,y+28);close();
            spaced("CARMA PICK",x+13,y+19,12,1.2,ink);
        }
        box(x,y+imageH,w,1,ruleInk);
        box(x,y+h-1,w,2,ruleInk);
        const int offset=compact?0:std::max(0,(h-imageH-82)/2);
        const auto* model=has(v.names[i])?v.names[i]:"Vehicle";
        text(model,x+margin,y+imageH+offset+(compact?21:34),compact?17:27,dark,w-2*margin,
            fromLeft,true,!compact,compact?14:20);
        galleryPrice(v.totals[i],x+margin,y+imageH+offset+(compact?41:65),w-2*margin,compact?16:24);
    }

    void gallerySolo(const View& v,int y,int h){
        constexpr int photoW=528,labelW=galleryWidth-photoW,margin=20,limit=labelW-2*margin;
        galleryPhoto(v.samples[0],hero+labelW,y,photoW,h);
        box(hero,y,labelW,h,0xffffff);
        box(hero,y+h-1,labelW,1,ruleInk);
        box(hero+labelW,y,1,h,border);
        box(hero+margin,y+41,26,2,teal);

        const auto* model=has(v.names[0])?v.names[0]:"Vehicle";
        char firstLine[112]{};
        size_t split=0;
        font(30,true,true);
        if(advance(model)>limit*1.24){
            const size_t mid=std::strlen(model)/2;
            size_t nearest=mid;
            for(size_t i=1;model[i]&&i<sizeof firstLine;++i){
                if(model[i]!=' '||!model[i+1])continue;
                const auto distance=i<mid?mid-i:i-mid;
                if(distance<nearest){split=i;nearest=distance;}
            }
        }
        int priceY=y+170;
        if(split){
            std::memcpy(firstLine,model,split);
            text(firstLine,hero+margin,y+119,29,dark,limit,fromLeft,true,true,19);
            text(model+split+1,hero+margin,y+154,29,dark,limit,fromLeft,true,true,19);
            priceY=y+195;
        }else text(model,hero+margin,y+132,30,dark,limit,fromLeft,true,true,19);
        galleryPrice(v.totals[0],hero+margin,priceY,limit,23);
    }

    void gallery(const View& v){
        const unsigned cards=std::min(v.features,3u);
        if(!cards)return;

        constexpr int area=screenRight-hero, bottom=627, y=286, h=bottom-y;
        constexpr int gap=15, compactH=(h-gap)/2;

        cairo_save(c);
        clip(hero,photoY,area,642-photoY);
        ad(v.category);
        if(cards==1)gallerySolo(v,y,h);
        else if(cards==2){
            constexpr int w=(area-gap)/2;
            galleryCard(v,0,hero,y,w,h,215,false);
            galleryCard(v,1,hero+w+gap,y,area-w-gap,h,215,false);
        }else{
            constexpr int main=483,other=area-main-gap;
            galleryCard(v,0,hero,y,main,h,240,false);
            galleryCard(v,1,hero+main+gap,y,other,compactH,compactH-49,true);
            galleryCard(v,2,hero+main+gap,y+compactH+gap,other,h-compactH-gap,
                h-compactH-gap-49,true);
        }
        cairo_restore(c);
    }
