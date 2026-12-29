#pragma once
// 1.10 draw2d accepts encoded images. Keep one opaque, top-down BMP
// for the current prompt. Changing the price or button legend rebuilds
// the image once. No texture creation, file I/O or text layout per frame.
namespace repairPanel {
using namespace invoice;
enum class Stage { wait, moving, shortfall, review, pay, processing, receipt, scrap, sell, confirmSale, sold, refused };
struct Content {
    const char* title;
    const char* damage;
    unsigned price;
    int account,cash,missing;
    Stage stage;
    unsigned device;
    bool joey,banner;
    bool same(const Content& b)const{
        return title==b.title&&damage==b.damage&&price==b.price&&account==b.account&&cash==b.cash&&
            missing==b.missing&&stage==b.stage&&device==b.device&&joey==b.joey&&banner==b.banner;
    }
};
struct Panel {
    static constexpr int stride=1280,maxHeight=260,header=56;
    static constexpr unsigned white=0xfbfafc,soft=0xe4e3ed,night=0x20202d,pink=0xf296ac;
    alignas(16) unsigned char buf[header+4*stride*maxHeight]{};
    int id=-1;
    Content prev{};
    cairo* ctx=nullptr;
    void color(unsigned rgb){
        cairo_set_source_rgb(ctx,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
    }
    void box(double x,double y,double w,double h,unsigned rgb){
        color(rgb);cairo_rectangle(ctx,x,y,w,h);cairo_fill(ctx);
    }
    double label(const char* str,double x,double baseline,double px,unsigned rgb,
                 double limit,bool condensed=false,bool right=false,bool bold=true){
        cairo_save(ctx);
        cairo_select_font_face(ctx,condensed?"Liberation Sans":"Montserrat",0,bold?1:0);
        cairo_set_font_size(ctx,px);
        Metrics m{};cairo_text_extents(ctx,str,&m);
        double sx=std::min(condensed?.55:1.,limit/std::max(1.,m.xAdvance));
        double span=m.xAdvance*sx;
        cairo_translate(ctx,right?x-span:x,baseline);
        cairo_scale(ctx,sx,1);color(rgb);
        cairo_move_to(ctx,0,0);cairo_show_text(ctx,str);
        if(condensed){cairo_move_to(ctx,1.25,0);cairo_show_text(ctx,str);}
        cairo_restore(ctx);
        return span;
    }
    double button(double x,double y,const char* text,bool accept,unsigned device){
        if(device){
            const auto ring=device==PENGVIN_PAD_VENDOR_PLAYSTATION?white:accept?0x9fcf91u:0xf19389u;
            color(ring);cairo_arc(ctx,x-11,y-7,10,0,6.28318531);cairo_fill(ctx);
            color(night);cairo_arc(ctx,x-11,y-7,8,0,6.28318531);cairo_fill(ctx);
            if(device==PENGVIN_PAD_VENDOR_PLAYSTATION){
                color(ring);cairo_set_line_width(ctx,1.8);
                if(accept){
                    cairo_move_to(ctx,x-15,y-11);cairo_line_to(ctx,x-7,y-3);
                    cairo_move_to(ctx,x-15,y-3);cairo_line_to(ctx,x-7,y-11);
                }else cairo_arc(ctx,x-11,y-7,4.7,0,6.28318531);
                cairo_stroke(ctx);
            }else label(accept?"A":"B",x-16,y-2,14,ring,11);
            x-=28;
        }else{
            const double size=accept?44:33;
            box(x-size,y-16,size,18,white);
            label(accept?"Enter":"Esc",x-size+4,y-2,14,night,size-7);
            x-=size+7;
        }
        return x-label(text,x,y,22,white,135,true,true)-22;
    }
    void layout(const Content& b,int w,int h){
        box(0,0,w,h,night);
        box(0,0,w,1,0x555462);
        if(b.stage>=Stage::sell){
            const bool confirm=b.stage==Stage::confirmSale,blocked=b.stage==Stage::refused,paid=b.stage==Stage::sold;
            const bool wreck=b.missing==int(pricing::Damage::totaled);
            char line[192]{};
            const auto price=Dollars(b.price);
            std::snprintf(line,sizeof line,"%s%s",b.joey?"BONUS VEHICLE   /   ":"",b.title);
            label(line,22,32,24,0xe3c1fc,w-44,true);
            if(blocked||paid)std::snprintf(line,sizeof line,"%s",blocked?"SALE UNAVAILABLE":"VEHICLE SOLD");
            else std::snprintf(line,sizeof line,"%s %s%s",wreck?"SCRAP FOR":"SELL FOR",price.s,confirm?"?":"");
            label(line,22,77,40,white,w-44,true);
            box(22,90,w-44,2,pink);
            if(blocked)std::snprintf(line,sizeof line,"%s",b.damage);
            else if(paid)std::snprintf(line,sizeof line,"%s deposited in BuckMe.",price.s);
            else if(wreck)std::snprintf(line,sizeof line,"Totaled. Scrap value only.");
            else if(!b.cash)std::snprintf(line,sizeof line,"No repairs needed.");
            else std::snprintf(line,sizeof line,"%s damage    %s  −  %s",b.damage,Dollars(b.account).s,Dollars(b.cash).s);
            label(line,22,121,17,soft,w-44,false,false,false);
            if(!blocked&&!paid){
                if(confirm)label("This vehicle and its upgrades will be lost.",22,150,16,white,w-44,false,false,false);
                auto right=button(w-22,h-17,confirm?"CONFIRM":wreck?"SCRAP":"SELL",true,b.device);
                if(confirm)button(right,h-17,"CANCEL",false,b.device);
                else if(b.joey)label("Permanent sale",22,h-18,15,soft,w-185);
                else if(b.cash&&b.account-b.cash<250)label("Minimum offer",22,h-18,15,soft,w-185);
            }
            return;
        }
        if(b.stage==Stage::scrap){
            // Keep the game's own warning, car name and Yes/No glyphs below us.
            if(b.banner){
                label("TOTALED    /    SCRAP VALUE ONLY",44,36,22,0xe3c1fc,470,true);
                auto span=label(b.damage?"SALE UNAVAILABLE":"SCRAP FOR $250?",44,83,39,white,680,true);
                box(44,97,span+65,2,pink);
                for(unsigned i=0;i<140;++i){
                    auto mix=[&](unsigned shift){
                        return ((((pink>>shift)&255)*(140-i)+((night>>shift)&255)*i)/140)<<shift;
                    };
                    box(int(44+span+65)+int(i),97,1,2,mix(0)|mix(8)|mix(16));
                }
            }else{
                label("TOTALED",22,30,24,0xe3c1fc,124,true);
                label(b.damage?"SALE UNAVAILABLE":"SCRAP VALUE   $250",22,68,34,white,w-42,true);
                label(b.title,22,99,17,white,w-40);
                box(22,111,w-44,1,0x565665);
                label(b.damage?b.damage:"Too damaged for resale.",22,137,16,soft,w-40,false,false,false);
            }
            return;
        }
        int left=b.banner?44:22;
        int by=b.banner?80:53;
        char line[180]{};
        const auto price=Dollars(b.price);
        bool done=b.stage==Stage::receipt,busy=b.stage==Stage::processing;
        bool offer=b.stage==Stage::review||b.stage==Stage::pay;
        if(done||busy)std::snprintf(line,sizeof line,"%s",done?"REPAIR COMPLETE":"REPAIRING VEHICLE");
        else std::snprintf(line,sizeof line,b.stage==Stage::pay?"CONFIRM PAYMENT OF %s?":"REPAIR FOR %s?",price.s);
        auto span=label(line,left,by,b.banner?42:39,white,w-2*left-8,true);
        const double lineWidth=std::min(w-2.*left,std::max(360.,span+105));
        for(int i=0;i<int(lineWidth);++i){
            double t=std::clamp((lineWidth-i)/145.,0.,1.);
            auto interp=[&](int shift){
                double a=(pink>>shift)&255,bg=(night>>shift)&255;
                return unsigned(bg+t*(a-bg))<<shift;
            };
            box(left+i,by+15,1,2,interp(0)|interp(8)|interp(16));
        }
        if(done)std::snprintf(line,sizeof line,"%s",b.title);
        else std::snprintf(line,sizeof line,"%s   /   %s damage",b.title,b.damage);
        label(line,left,by+55,21,white,w-2*left,false,false,false);
        if(done&&b.account&&b.cash)std::snprintf(line,sizeof line,"%s paid     •     BuckMe  %s     +     Cash  %s",
            price.s,Dollars(b.account).s,Dollars(b.cash).s);
        else if(done)std::snprintf(line,sizeof line,"%s paid %s",price.s,b.account?"with BuckMe":"in cash");
        else if(busy)std::snprintf(line,sizeof line,"Please wait…");
        else if(b.stage==Stage::moving)std::snprintf(line,sizeof line,"Stop the vehicle to continue.");
        else if(b.stage==Stage::wait)std::snprintf(line,sizeof line,"Checking funds…");
        else if(b.stage==Stage::shortfall)std::snprintf(line,sizeof line,"You need %s more%s.",Dollars(b.missing).s,b.joey?" in cash":"");
        else if(b.joey)std::snprintf(line,sizeof line,"Cash  %s     •     Joey’s 50%% discount applied",price.s);
        else if(b.account&&b.cash)std::snprintf(line,sizeof line,"BuckMe  %s     +     Cash  %s",Dollars(b.account).s,Dollars(b.cash).s);
        else std::snprintf(line,sizeof line,"%s  %s",b.cash?"Cash":"BuckMe",price.s);
        label(line,left,by+87,19,b.stage==Stage::shortfall?pink:soft,w-2*left-(b.banner?290:0),false,false,false);
        if(!busy){
            auto edge=button(w-30,h-22,done?"LEAVE":"CANCEL",false,b.device);
            if(offer)button(edge,h-22,b.stage==Stage::pay?"PAY":"REVIEW",true,b.device);
        }
    }
    void release(){
        if(id>=0&&api->draw2d.release_texture)api->draw2d.release_texture(api->draw2d.ctx,id);
        id=-1;
    }
    bool paint(const Content& b,int w,int h){
        unsigned bytes=w*h*4;
        auto word=[&](int pos,uint32_t v){std::memcpy(buf+pos,&v,4);};
        buf[0]='B';buf[1]='M';word(2,header+bytes);word(10,header);
        word(14,40);word(18,w);word(22,uint32_t(-h));word(26,0x00200001);word(34,bytes);
        auto* target=cairo_image_surface_create_for_data(buf+header,0,w,h,w*4);
        ctx=cairo_create(target);
        layout(b,w,h);
        cairo_surface_flush(target);
        bool valid=!cairo_status(ctx)&&!cairo_surface_status(target);
        cairo_destroy(ctx);cairo_surface_destroy(target);ctx=nullptr;
        if(!valid)return false;
        id=api->draw2d.create_texture_memory(api->draw2d.ctx,buf,header+bytes);
        prev=b;
        return id>=0;
    }
    bool sale(const Content& view,unsigned width,unsigned height){
        auto& d=api->draw2d;
        if(!d.create_texture_memory||!d.release_texture||!d.draw_image||!width||!height)return false;
        int w=464,h=view.stage==Stage::confirmSale?211:view.stage==Stage::sell?181:146;
        if(id<0||!prev.same(view)){
            release();
            if(!paint(view,w,h))return false;
        }
        float s=std::min(width/1280.f,height/720.f);
        d.draw_image(d.ctx,id,(width-1280*s)*.5f,height-h*s,w*s,h*s,1);
        return true;
    }
    bool scrap(const char* car,const char* reason,bool dialog,float width,float height){
        auto& d=api->draw2d;
        if(!d.create_texture_memory||!d.release_texture||!d.draw_image)return false;
        Content view{car,reason,250,0,0,0,Stage::scrap,0,false,dialog};
        int w=dialog?1280:408,h=dialog?109:154;
        if(id<0||!prev.same(view)){
            release();
            if(!paint(view,w,h))return false;
        }
        float s=std::min(width/1280.f,height/720.f),x=(width-1280*s)*.5f;
        float y=dialog?height*.7f:height-h*s;
        if(dialog)d.rect(d.ctx,0,y,width,h*s,0x20202dff);
        d.draw_image(d.ctx,id,x,y,w*s,h*s,1);
        return true;
    }
    bool display(Content b,unsigned width,unsigned height){
        auto& d=api->draw2d;
        if(!d.create_texture_memory||!d.release_texture||!d.draw_image)return false;
        const int w=b.banner?1280:610,h=b.banner?198:214;
        if(id<0||!prev.same(b)){
            release();
            if(!paint(b,w,h))return false;
        }
        const float scale=std::min(height/720.f,width/(b.banner?1280.f:930.f));
        float x=b.banner?(width-w*scale)*.5f:0.f,y=height-h*scale;
        if(b.banner){
            const float top=std::min(height*.72f,y);
            d.rect(d.ctx,0,top,float(width),height-top,0x20202dff);
        }else{
            // Pay 'n' Spray caches its old quote in the lower left and
            // its Buy/Exit controls at the right edge of the footer.
            d.rect(d.ctx,0,0,float(width),float(height),0x09091465);
            const float strip=height-53*scale;
            d.rect(d.ctx,0,strip,float(width),height-strip,0x20202dff);
        }
        d.draw_image(d.ctx,id,x,y,w*scale,h*scale,1);
        return true;
    }
} panel;
}
