#pragma once
// Draw the service page directly into the 512 x 1024 phone target. Cairo's
// stable C ABI keeps the workshop build independent of development headers.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
namespace invoice {
extern "C" {
struct cairo;struct surface;
struct Metrics { double left,top,width,height,xAdvance,yAdvance; };
surface* cairo_image_surface_create_for_data(unsigned char*,int,int,int,int);
int cairo_surface_status(surface*);
void cairo_surface_flush(surface*);
void cairo_surface_destroy(surface*);
cairo* cairo_create(surface*);
void cairo_destroy(cairo*);
void cairo_save(cairo*);
void cairo_restore(cairo*);
void cairo_translate(cairo*,double,double);
void cairo_scale(cairo*,double,double);
void cairo_set_source_surface(cairo*,surface*,double,double);
void cairo_paint(cairo*);
void cairo_clip(cairo*);
int cairo_status(cairo*);
void cairo_set_source_rgb(cairo*,double,double,double);
void cairo_rectangle(cairo*,double,double,double,double);
void cairo_fill(cairo*);
void cairo_arc(cairo*,double,double,double,double,double);
void cairo_move_to(cairo*,double,double);
void cairo_line_to(cairo*,double,double);
void cairo_close_path(cairo*);
void cairo_new_path(cairo*);
void cairo_set_line_width(cairo*,double);
void cairo_stroke(cairo*);
void cairo_select_font_face(cairo*,const char*,int,int);
void cairo_set_font_size(cairo*,double);
void cairo_text_extents(cairo*,const char*,Metrics*);
void cairo_show_text(cairo*,const char*);
}
constexpr unsigned width=512,height=1024;
using Pixel=uint32_t;
constexpr Pixel brand=0x083c32,lime=0xd1fa81;
constexpr Pixel ink=0x13221e,muted=0x35493f,divider=0xd2dcd6;
constexpr Pixel page=0xf0f3ef,paper=0xffffff,tint=0xe7eee7;
constexpr Pixel warning=0x8b321e,warningTint=0xf8eae2;
struct Dollars {
    char s[24]{};
    explicit Dollars(unsigned v){
        char tmp[16];int n=std::snprintf(tmp,sizeof tmp,"%u",v);
        unsigned j=0;s[j++]='$';
        for(int i=0;i<n;i++){
            if(i&&(n-i)%3==0)s[j++]=',';
            s[j++]=tmp[i];
        }
    }
};
enum State { checking, available, preview, invalid, funds, picker, sending, refund, waiting };
struct Photo {Pixel* pixels=nullptr;int w=0,h=0;};
struct Window {
    uint64_t model=0;
    const char* names[5]{};
    char owners[5]{};
    bool loaded[5]{};
    unsigned top=0;
    bool unavailable=false,hasPhoto=false,garage=false,opening=false;
    bool same(const Window& b)const{
        if(opening||b.opening)return opening==b.opening;
        return model==b.model&&top==b.top&&unavailable==b.unavailable&&hasPhoto==b.hasPhoto&&garage==b.garage&&
            std::equal(owners,owners+5,b.owners)&&std::equal(loaded,loaded+5,b.loaded)&&
            std::equal(names,names+5,b.names);
    }
};
struct Bill {
    const char* title;
    const char* condition;
    uint32_t base,distance,repair,markup;
    State state;
    bool focused;
    uint32_t position=0,count=0;
    bool choices=false,only=false;
    Window list{};
    uint32_t vehicleId=0;
    char owner=0;
    bool loaded=false;
    bool actions=false;
    unsigned actionRow=0;
    uint32_t total()const{return base+distance+(only?0:repair+markup);}
    bool same(const Bill& b)const{
        if(owner!=b.owner||loaded!=b.loaded||actions!=b.actions||actionRow!=b.actionRow)return false;
        return vehicleId==b.vehicleId&&list.same(b.list)&&choices==b.choices&&only==b.only&&position==b.position&&count==b.count&&title==b.title&&condition==b.condition&&base==b.base&&distance==b.distance&&
          repair==b.repair&&markup==b.markup&&state==b.state&&focused==b.focused;
    }
};
struct Canvas {
    cairo* c{};
    void color(Pixel rgb){
        // Swap red and blue while drawing so the little-endian surface is RGBA.
        cairo_set_source_rgb(c,(rgb&255)/255.,((rgb>>8)&255)/255.,(rgb>>16)/255.);
    }
    void box(double x,double y,double w,double h,Pixel rgb,double radius=0){
        color(rgb);
        if(!radius)cairo_rectangle(c,x,y,w,h);
        else{
            constexpr double q=1.570796326795;
            cairo_arc(c,x+w-radius,y+radius,radius,-q,0);
            cairo_arc(c,x+w-radius,y+h-radius,radius,0,q);
            cairo_arc(c,x+radius,y+h-radius,radius,q,2*q);
            cairo_arc(c,x+radius,y+radius,radius,2*q,3*q);
            cairo_close_path(c);
        }
        cairo_fill(c);
    }
    void circle(double x,double y,double r,Pixel rgb){
        color(rgb);cairo_arc(c,x,y,r,0,6.28318530718);cairo_fill(c);
    }
    void stroke(double x,double y,double u,double v,int w,Pixel rgb){
        color(rgb);cairo_set_line_width(c,w);cairo_move_to(c,x,y);cairo_line_to(c,u,v);cairo_stroke(c);
    }
    void type(const char* s,int x,int y,double size,Pixel rgb,int max,int align=0,bool bold=true,bool italic=false){
        cairo_select_font_face(c,"Montserrat",italic?1:0,bold?1:0);
        Metrics m{};
        cairo_set_font_size(c,size);cairo_text_extents(c,s,&m);
        if(m.xAdvance>max){cairo_set_font_size(c,size*max/m.xAdvance);cairo_text_extents(c,s,&m);}
        color(rgb);cairo_move_to(c,x-align*m.xAdvance*.5,y);cairo_show_text(c,s);cairo_new_path(c);
    }
    static constexpr int left=28,right=484;
    void rule(int x,int y,int width,Pixel color=divider){
        box(x,y,width,2,color);
    }
    void chevron(int x,int y,Pixel color){
        stroke(x,y-8,x+8,y,4,color);
        stroke(x+8,y,x,y+8,4,color);
    }
    void action(const char* label,int y,Pixel background,Pixel foreground){
        box(left,y,right-left,72,background,12);
        type(label,256,y+46,29,foreground,right-left-30,1);
    }
    void footer(const char* label){
        type(label,256,964,26,muted,right-left,1);
    }
    void row(const char* label,unsigned amount,int y){
        type(label,48,y,28,ink,254);
        type(Dollars(amount).s,464,y,29,ink,153,2);
    }
    void scooter(){
        cairo_save(c);
        cairo_translate(c,19,16);
        cairo_scale(c,.78,.78);
        for(int x:{56,114}){
            circle(x,100,15,paper);circle(x,100,8,brand);circle(x,100,3,lime);
        }
        stroke(74,94,100,94,7,lime);stroke(94,95,106,66,8,lime);
        stroke(106,66,113,92,7,lime);stroke(95,65,111,65,6,lime);
        box(42,78,42,16,lime,8);box(52,69,30,6,paper,3);
        box(23,77,16,4,lime,2);box(15,86,21,4,lime,2);
        circle(114,65,5,paper);
        cairo_restore(c);
    }
    Photo portrait{};
    void idTag(unsigned serial,int x,int y,Pixel rgb){
        if(!serial)return;
        char t[24];
        std::snprintf(t,sizeof t,"ID %u",serial);
        type(t,x,y,22,rgb,174,2);
    }
    void selection(const Bill& b){
        type(b.list.garage?"GARAGE":b.owner=='J'?"JASON’S VEHICLE":b.owner=='L'?"LUCIA’S VEHICLE":"MY VEHICLES",left,174,23,muted,310);
        char seq[42];
        if(b.position)std::snprintf(seq,sizeof seq,"%u / %u",b.position,b.count);
        else std::snprintf(seq,sizeof seq,"%u",b.count);
        type(seq,right,174,24,ink,125,2);
        if(!b.count){
            box(left,198,right-left,142,paper,12);
            type("No vehicles listed",48,260,32,ink,416);
            footer("Back to phone");
            return;
        }
        box(left,198,right-left,272,paper,12);
        if(portrait.pixels&&portrait.w>0&&portrait.h>0){
            auto* src=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(portrait.pixels),0,
                portrait.w,portrait.h,portrait.w*4);
            cairo_save(c);
            cairo_rectangle(c,34,204,444,222);
            cairo_clip(c);
            cairo_translate(c,34,204);cairo_scale(c,444./portrait.w,222./portrait.h);
            cairo_set_source_surface(c,src,0,0);
            cairo_paint(c);
            cairo_restore(c);
            cairo_surface_destroy(src);
        }else{
            box(34,204,444,222,tint,8);
            type(b.title,256,328,35,ink,408,1);
        }
        const Pixel status=b.list.unavailable?warning:brand;
        circle(49,443,5,status);
        type(b.condition,64,451,25,status,b.vehicleId?222:397);
        idTag(b.vehicleId,464,451,muted);
        const int shown=int(std::min(5u,b.count-b.list.top));
        box(left,489,right-left,shown*65,paper,12);
        for(int i=0;i<shown;++i){
            const int y=489+i*65;
            const unsigned row=b.list.top+i;
            const bool current=row+1==b.position;
            if(current)box(left,y,right-left,65,brand,10);
            else if(i&&row!=b.position)rule(46,y,420);
            char num[10];
            std::snprintf(num,sizeof num,"%02u",row+1);
            type(num,46,y+42,21,current?lime:muted,42);
            int end=434;
            if(b.list.owners[i]){
                const bool j=b.list.owners[i]=='J';
                circle(end-18,y+32,18,j?0x9cd8fb:0xffbdce);
                type(j?"J":"L",end-18,y+41,26,ink,24,1);
                end-=45;
            }
            if(b.list.loaded[i]){
                const auto fg=current?lime:brand,bg=current?brand:paper;
                box(end-29,y+17,16,12,fg,3);box(end-25,y+21,8,8,bg);
                box(end-38,y+24,34,23,fg,4);rule(end-36,y+33,30,bg);
                end-=46;
            }
            type(b.list.names[i]?b.list.names[i]:"Vehicle",92,y+42,28,current?paper:ink,end-96);
            if(current)chevron(451,y+33,lime);
        }
        if(b.count>5){
            box(494,489,5,325,divider,2);
            const double thumb=std::max(20.,325.*5/b.count);
            box(494,489+(325-thumb)*b.list.top/(b.count-5),5,thumb,brand,2);
        }
        action(!b.position?"Choose a vehicle":b.list.unavailable?"View details":"Review request",
            850,!b.position?tint:b.list.unavailable?brand:lime,b.position&&b.list.unavailable?paper:brand);
        footer(b.count>1?"Up / Down to browse":"Back to phone");
    }
    void membership(const Bill& b){
        type("YOUR MEMBERSHIP",left,174,23,muted,430);
        type("Return Premium?",left,223,43,ink,right-left);
        box(left,251,right-left,444,paper,12);
        type("One-time refund",48,310,27,muted,416);
        type("+$12,500",46,387,62,brand,416);
        type("Paid to BuckMe",48,433,26,ink,416,0,false);
        rule(48,464,416);
        type("You’ll give up Premium and",48,516,27,ink,416,0,false);
        type("all remaining credits.",48,551,27,ink,416,0,false);
        type("Pay per request from now on.",48,600,27,ink,416,0,false);
        type("This change is permanent.",48,660,27,warning,416);
        action(b.state==waiting?"Checking refund…":"Return Premium",850,
            b.state==waiting?tint:brand,b.state==waiting?muted:paper);
        footer(b.state==waiting?"Please wait":"Back to keep Premium");
    }
    void vehicleActions(const Bill& b){
        // Preserve the four standard selection positions. The old Premium
        // row is a way back to the list. Only Request can spend money.
        const char* first=b.state==invalid?"Request unavailable":b.state==checking?"Checking vehicle…":
            b.state==funds?"Insufficient funds":b.state==sending?"Request sent":"Request";
        const char* labels[]={first,"Back to vehicles","Set / remove destination","Rename"};
        const int y0=b.state==invalid?535:702;
        box(left,y0,right-left,264,paper,12);
        for(unsigned i=0;i<4;++i){
            const bool selected=b.actionRow==i;
            const int y=y0+66*i;
            const bool order=!i&&b.state==available;
            const Pixel fg=selected?(order?brand:paper):(!i&&!order?muted:ink);
            if(selected)box(left,y,right-left,66,order?lime:brand,10);
            else if(i&&i!=b.actionRow+1)rule(46,y,420);
            type(labels[i],48,y+43,28,fg,order?213:381);
            if(order)type(Dollars(b.total()).s,464,y+44,30,fg,191,2);
            else if(i)chevron(448,y+34,selected?lime:brand);
        }
    }
    void draw(const Bill& b){
        if(b.state==picker&&b.list.opening){
            box(0,0,512,1024,brand);
            cairo_save(c);
            cairo_translate(c,72,259);cairo_scale(c,2.25,2.25);
            scooter();cairo_restore(c);
            type("Scooter Bros",256,548,55,paper,442,1,true,true);
            type("Loading vehicles…",256,616,28,lime,442,1);
            return;
        }
        box(0,0,512,1024,page);
        box(0,0,512,132,brand);
        scooter();
        type("Scooter Bros",126,91,47,paper,356,0,true,true);
        if(b.state==picker){selection(b);return;}
        if(b.state==refund||b.state==waiting){membership(b);return;}
        type(b.owner=='J'?"JASON’S VEHICLE":b.owner=='L'?"LUCIA’S VEHICLE":"YOUR VEHICLE",left,174,23,muted,284);
        idTag(b.vehicleId,right,174,muted);
        type(b.title,left,223,41,ink,right-left);
        if(b.state==checking&&b.vehicleId){
            box(left,251,right-left,114,paper,12);
            type("Checking registration…",48,320,32,ink,416);
            action("Back to vehicles",850,tint,brand);
            return;
        }
        if(b.state==invalid){
            box(left,251,right-left,222,paper,12);
            type("Delivery unavailable",48,312,32,warning,416);
            type(b.condition,48,357,27,ink,416);
            rule(48,384,416);
            type("No order placed",48,435,27,muted,416);
            if(b.actions)vehicleActions(b);
            else action("Back to vehicles",850,brand,paper);
            return;
        }
        if(b.actions){
            cairo_save(c);cairo_translate(c,0,251*.16);cairo_scale(c,1,.84);
        }
        box(left,251,right-left,520,paper,12);
        if(b.choices){
            box(40,265,432,58,tint,10);
            box(b.only?40:244,265,b.only?204:228,58,brand,10);
            type("‹  Delivery only",142,302,24,b.only?paper:muted,191,1);
            type("Delivery + repair  ›",358,302,24,b.only?muted:paper,218,1);
        }else type(b.repair?"Delivery + repair":"Delivery",48,305,34,ink,416);
        type(b.condition,48,358,26,muted,416);
        rule(48,376,416);
        const bool clean=!b.repair&&!b.only&&!b.choices;
        row("Base rate",b.base,clean?456:419);row("Delivery distance",b.distance,clean?552:469);
        if(b.only){
            box(43,493,426,97,tint,8);
            type("Keep current damage",58,532,27,ink,396);
            type("No repair or service fee",58,566,25,muted,396,0,false);
        }else if(!clean){
            row("Garage repair",b.repair,519);row("Service fee (20%)",b.markup,569);
        }
        rule(48,609,416);
        type("Total",48,676,31,ink,125);
        type(Dollars(b.total()).s,464,680,54,brand,280,2);
        type("Pay with",48,737,26,muted,180);
        type("BuckMe",464,737,30,brand,202,2,true,true);
        if(b.actions){cairo_restore(c);vehicleActions(b);return;}
        const bool ready=b.state==available&&b.focused;
        const char* button=b.state==sending?"Request sent":b.state==preview?"Estimate only":b.state==checking?"Checking vehicle…":
            b.state==funds?"Insufficient funds":b.focused?"Request":"Select Request";
        if(ready){
            box(left,850,right-left,72,lime,12);
            type(button,48,896,32,brand,190);
            type(Dollars(b.total()).s,464,896,33,brand,208,2);
        }else action(button,850,b.state==funds?warningTint:tint,b.state==funds?warning:ink);
        footer(b.state==sending?"Check the order in BuckMe":b.state==preview?"Premium orders are paused":
            !b.focused?"Move up to select Request":b.choices?"Left / Right to change service":"Back to vehicles");
    }
    bool render(Pixel* data,const Bill& b){
        auto* surface=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(data),0,width,height,width*4);
        c=cairo_create(surface);draw(b);cairo_surface_flush(surface);
        bool ok=!cairo_status(c)&&!cairo_surface_status(surface);
        cairo_destroy(c);cairo_surface_destroy(surface);c=nullptr;
        return ok;
    }
};
}
