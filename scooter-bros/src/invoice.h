#pragma once
// Draw the service page directly into the 512 x 1024 phone target. Cairo's
// stable C ABI keeps the workshop build independent of development headers.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include "nickname.h"
#include "quote.h"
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
void cairo_rotate(cairo*,double);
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
constexpr Pixel page=0x121015,bar=0x252229,panel=0x28252d,focusFill=0x343039;
constexpr Pixel ink=0xfaf9fc,muted=0xc1bbc7,divider=0x48434f;
constexpr Pixel mint=0xa0efd5,deep=0x102d25,warning=0xffba9d;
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
    nicknames::Name nick[5]{};
    pricing::Damage health[5]{};
    const char* registrations[5]{};
    bool same(const Window& b)const{
        if(opening||b.opening)return opening==b.opening;
        return model==b.model&&top==b.top&&unavailable==b.unavailable&&hasPhoto==b.hasPhoto&&garage==b.garage&&
            std::equal(owners,owners+5,b.owners)&&std::equal(loaded,loaded+5,b.loaded)&&
            std::equal(names,names+5,b.names)&&std::equal(nick,nick+5,b.nick)&&
            std::equal(health,health+5,b.health)&&
            std::equal(registrations,registrations+5,b.registrations);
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
    nicknames::Name nick{};
    const char* titleStatus=nullptr;
    uint32_t deliveryTotal()const{return base+distance;}
    uint32_t repairTotal()const{return deliveryTotal()+repair+markup;}
    uint32_t total()const{return only?deliveryTotal():repairTotal();}
    bool compare()const{return choices&&repair&&(state==available||state==funds);}
    bool same(const Bill& b)const{
        if(!(nick==b.nick)||owner!=b.owner||loaded!=b.loaded||actions!=b.actions||actionRow!=b.actionRow||
           titleStatus!=b.titleStatus)return false;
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
        cairo_select_font_face(c,bold?"Montserrat":"Montserrat SemiBold",italic?1:0,bold?1:0);
        Metrics m{};
        cairo_set_font_size(c,size);cairo_text_extents(c,s,&m);
        if(m.xAdvance>max){cairo_set_font_size(c,size*max/m.xAdvance);cairo_text_extents(c,s,&m);}
        color(rgb);cairo_move_to(c,x-align*m.xAdvance*.5,y);cairo_show_text(c,s);cairo_new_path(c);
    }
    static constexpr int left=20,right=492,span=right-left;
    Photo portrait{};
    void rule(int y){box(40,y,432,2,divider);}
    void focusRow(int y,int h,bool selected){
        if(selected)box(left,y,span,h,ink,13);
        int inset=selected?3:0;
        box(left+inset,y+inset,span-2*inset,h-2*inset,selected?focusFill:panel,10);
    }
    void chevron(int x,int y,Pixel rgb,int direction=1){
        stroke(x,y-11,x+10*direction,y,4,rgb);
        stroke(x+10*direction,y,x,y+11,4,rgb);
    }
    void scooter(int x,int y,double scale){
        cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,scale,scale);cairo_translate(c,-75,-88);
        for(int wheel:{56,114}){
            circle(wheel,100,15,ink);circle(wheel,100,8,deep);circle(wheel,100,3,mint);
        }
        stroke(74,94,100,94,7,mint);stroke(94,95,106,66,8,mint);
        stroke(106,66,113,92,7,mint);stroke(95,65,111,65,6,mint);
        box(42,78,42,16,mint,8);box(52,69,30,6,ink,3);
        box(23,77,16,4,mint,2);box(15,86,21,4,mint,2);circle(114,65,5,ink);
        cairo_restore(c);
    }
    void header(){
        box(0,0,width,74,bar);
        chevron(36,37,ink,-1);
        type("Scooter Bros",256,47,28,ink,326,1);
        scooter(452,37,.64);
    }
    void action(const char* label,Pixel fg,bool selected=true){
        focusRow(864,76,selected);
        type(label,42,912,28,fg,380);
        if(selected)chevron(452,902,fg);
    }
    void footer(const char* label){type(label,256,987,24,muted,458,1,false);}
    void idTag(unsigned serial,int y,int x=469){
        if(!serial)return;
        char t[24];std::snprintf(t,sizeof t,"ID %u",serial);
        type(t,x,y,22,muted,145,2);
    }
    void badges(int& end,int y,char owner,bool loaded,Pixel bg){
        if(owner){
            const bool j=owner=='J';
            circle(end-18,y,18,j?0x9cd8fb:0xffbdce);
            type(j?"J":"L",end-18,y+9,25,deep,24,1);
            end-=46;
        }
        if(loaded){
            box(end-26,y-15,16,12,mint,3);box(end-22,y-11,8,8,bg);
            box(end-35,y-8,34,23,mint,4);box(end-33,y+1,30,2,bg);
            end-=44;
        }
    }
    // One fixed column. The selected car always has a text description too.
    void healthMark(int x,int y,pricing::Damage value){
        using pricing::Damage;
        constexpr Pixel red=0xff686f;
        switch(value){
            case Damage::clean:    circle(x,y,9,0x64e6a4);break;
            case Damage::cosmetic: circle(x,y,9,0xffdc59);break;
            case Damage::moderate: circle(x,y,9,0xff9847);break;
            case Damage::severe:   circle(x,y,9,red);break;
            case Damage::disabled:
                color(red);cairo_move_to(c,x,y-13);cairo_line_to(c,x+13,y+10);
                cairo_line_to(c,x-13,y+10);cairo_close_path(c);cairo_fill(c);
                box(x-2,y-5,4,8,page,1);circle(x,y+6,2,page);break;
            case Damage::totaled:
                stroke(x-8,y-8,x+8,y+8,6,red);stroke(x-8,y+8,x+8,y-8,6,red);break;
            case Damage::unknown:
                box(x-9,y-2,18,4,0xb7b2bf,2);break;
        }
    }
    // Place the title in the photo margin, away from the damage indicator
    // and from the owner and cargo fields that use the end of each row.
    static bool clean(const char* status){return status&&!std::strcmp(status,"Clean title");}
    void registrationIcon(int x,int y,bool legal){
        const Pixel bg=legal?mint:warning;
        const Pixel fg=legal?deep:0x3c2117;
        box(x-17,y-13,34,26,bg,5);
        if(legal){
            stroke(x-10,y,x-3,y+6,4,fg);
            stroke(x-4,y+6,x+10,y-7,4,fg);
        }else{
            box(x-2,y-9,4,11,fg,2);
            circle(x,y+7,2.5,fg);
        }
    }
    void selection(const Bill& b){
        type(b.list.garage?"Garage":"My vehicles",
            24,120,28,ink,317);
        char seq[42];
        if(b.position)std::snprintf(seq,sizeof seq,"%u / %u",b.position,b.count);
        else std::snprintf(seq,sizeof seq,"%u",b.count);
        type(seq,487,120,25,muted,142,2,false);
        if(!b.count){
            focusRow(150,114,false);
            type("No vehicles listed",42,218,29,ink,416);
            footer("Back to phone");
            return;
        }
        box(left,142,span,322,panel,12);
        if(portrait.pixels&&portrait.w>0&&portrait.h>0){
            auto* src=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(portrait.pixels),0,
                portrait.w,portrait.h,portrait.w*4);
            cairo_save(c);
            cairo_rectangle(c,26,148,460,230);cairo_clip(c);
            cairo_translate(c,26,148);cairo_scale(c,460./portrait.w,230./portrait.h);
            cairo_set_source_surface(c,src,0,0);cairo_paint(c);
            cairo_restore(c);cairo_surface_destroy(src);
        }else{
            box(26,148,460,230,bar,8);
            scooter(256,255,1.55);
        }
        if(b.titleStatus){
            const bool legal=clean(b.titleStatus);
            const int w=legal?196:307;
            box(36,157,w,44,page,9);
            registrationIcon(62,179,legal);
            type(b.titleStatus,89,188,25,legal?mint:warning,w-64);
        }
        type(b.title,40,411,27,ink,b.vehicleId?251:432);
        idTag(b.vehicleId,411);
        const unsigned slot=b.position-1-b.list.top;
        if(slot<5&&!b.list.unavailable)healthMark(46,438,b.list.health[slot]);
        else circle(46,438,5,warning);
        type(b.condition,67,446,24,b.list.unavailable?warning:mint,403,0,false);
        const int shown=int(std::min(5u,b.count-b.list.top));
        for(int i=0;i<shown;++i){
            const int y=482+74*i;
            const unsigned row=b.list.top+i;
            const bool current=row+1==b.position;
            focusRow(y,66,current);
            int end=445;
            badges(end,y+33,b.list.owners[i],b.list.loaded[i],current?focusFill:panel);
            if(b.list.registrations[i]){
                registrationIcon(end-18,y+33,clean(b.list.registrations[i]));
                end-=46;
            }
            const char* label=b.list.nick[i].text[0]?b.list.nick[i].text:b.list.names[i];
            healthMark(46,y+33,b.list.health[i]);
            type(label?label:"Vehicle",68,y+42,27,current?mint:ink,end-74,0,current);
            if(current)chevron(457,y+33,mint);
        }
        if(b.count>5){
            box(500,482,5,362,divider,2);
            const double thumb=std::max(20.,362.*5/b.count);
            box(500,482+(362-thumb)*b.list.top/(b.count-5),5,thumb,mint,2);
        }
        const char* choice=!b.position?"Choose a vehicle":b.list.unavailable?"View details":"Review request";
        box(left,864,span,76,b.position?mint:panel,11);
        type(choice,256,912,28,b.position?deep:muted,430,1);
        footer(b.count>1?"Up / Down to browse":"Back to phone");
    }
    void membership(const Bill& b){
        const bool pending=b.state==waiting;
        type(pending?"Returning Premium…":"Return Premium?",left,151,41,ink,span);
        type("Scooter Bros now bills each trip",left,215,27,ink,span,0,false);
        type("in dollars through BuckMe.",left,254,27,ink,span,0,false);
        type("Premium credits can’t be used.",left,293,27,ink,span,0,false);
        type("Return Premium to request a car.",left,356,27,mint,span);
        box(left,397,span,350,panel,12);
        type("One-time BuckMe refund",42,457,27,muted,424);
        type("+$12,500",40,537,62,mint,424);
        rule(570);
        type("Your membership ends and",42,619,27,ink,426,0,false);
        type("you lose any unused credits.",42,657,27,ink,426,0,false);
        type("Permanent once you save.",42,716,27,warning,426);
        action(pending?"Checking refund…":"Return Premium",pending?muted:mint,!pending);
        footer(pending?"Please wait":"Back keeps Premium and exits");
    }
    void icon(int x,int y,unsigned kind){
        circle(x,y,21,mint);
        if(kind==1){
            stroke(x+10,y,x-9,y,4,deep);
            stroke(x-1,y-8,x-10,y+1,4,deep);stroke(x-10,y-1,x-1,y+8,4,deep);
        }else if(kind==2){
            circle(x,y-3,11,deep);
            color(deep);cairo_move_to(c,x-10,y+1);cairo_line_to(c,x,y+14);
            cairo_line_to(c,x+10,y+1);cairo_close_path(c);cairo_fill(c);
            circle(x,y-3,5,mint);
        }else{
            cairo_save(c);cairo_translate(c,x,y);cairo_rotate(c,-.7853981634);
            box(-9,-5,17,10,deep,1);box(10,-5,4,10,deep,1);
            color(deep);cairo_move_to(c,-15,0);cairo_line_to(c,-10,-5);
            cairo_line_to(c,-10,5);cairo_close_path(c);cairo_fill(c);cairo_restore(c);
        }
    }
    void vehicleActions(const Bill& b){
        const char* first=b.state==invalid?"Request unavailable":b.state==checking?"Checking vehicle…":
            b.state==funds?"Insufficient funds":"Request";
        const char* labels[]={first,"Back to vehicles","Set / remove destination","Rename"};
        for(unsigned i=0;i<4;++i){
            const bool selected=b.actionRow==i;
            const int y=659+80*i;
            const bool order=!i&&b.state==available;
            focusRow(y,70,selected);
            const Pixel fg=order?mint:i?ink:b.state==funds?warning:muted;
            type(labels[i],41,y+45,27,fg,order?209:i?357:426,0,order||selected);
            if(order)type(Dollars(b.total()).s,468,y+46,32,fg,210,2);
            else if(i)icon(449,y+35,i);
        }
        if(b.actionRow==3)type("Choose two words for a nickname",256,1005,24,muted,455,1,false);
    }
    void option(int x,const char* title,unsigned amount,bool selected){
        const Pixel fg=selected?deep:ink;
        box(x,189,231,119,selected?mint:panel,12);
        type(title,x+15,227,24,fg,201,0,selected);
        type(Dollars(amount).s,x+14,283,41,fg,166);
        circle(x+197,268,13,selected?deep:muted);
        if(selected){
            stroke(x+190,268,x+195,273,3,mint);
            stroke(x+194,273,x+204,263,3,mint);
        }else circle(x+197,268,10,panel);
    }
    void row(const char* title,unsigned amount,int y){
        type(title,41,y,26,muted,260,0,false);
        type(Dollars(amount).s,470,y,27,ink,159,2,false);
    }
    void quote(const Bill& b){
        if(b.compare()){
            option(left,"Delivery only",b.deliveryTotal(),b.only);
            option(261,"Delivery + repair",b.repairTotal(),!b.only);
            if(b.focused){
                chevron(55,340,mint,-1);chevron(457,340,mint);
                type("Left / Right to change service",256,349,24,muted,372,1,false);
            }else type("Highlight Request to change service",256,349,24,muted,446,1,false);
        }else{
            box(left,189,span,119,panel,12);
            const char* label=b.only?"Delivery only":b.repair?"Delivery + repair":"Delivery";
            type(label,41,228,27,ink,422);
            type(Dollars(b.total()).s,39,283,43,mint,424);
        }
        box(left,373,span,267,panel,12);
        const bool clean=!b.only&&!b.repair;
        row("Base rate",b.base,clean?447:416);
        row("Delivery distance",b.distance,clean?519:460);
        if(b.only){
            type("Keep current damage",41,508,26,ink,430);
            type("No repair or service fee",41,545,24,muted,430,0,false);
        }else if(b.repair){
            row("Garage repair",b.repair,504);
            row("Service fee (20%)",b.markup,548);
        }
        rule(568);
        type("BuckMe total",41,615,28,ink,219);
        type(Dollars(b.total()).s,470,616,34,mint,207,2);
    }
    void service(const Bill& b){
        const int offset=b.titleStatus?9:0;
        int end=490;badges(end,116-offset,b.owner,b.loaded,page);
        if(b.vehicleId){idTag(b.vehicleId,125-offset,end-6);end-=149;}
        const bool named=b.nick.text[0];
        type(named?b.nick.text:b.title,22,130-offset,37,ink,end-28);
        const bool condition=b.state!=invalid&&b.state!=checking;
        if(named)type(b.title,22,165-offset,24,muted,condition?232:464,0,false);
        if(condition)type(b.condition,named?489:22,165-offset,24,named?mint:muted,named?215:464,named?2:0,false);
        if(b.titleStatus){
            const bool legal=clean(b.titleStatus);
            type(legal?"Clean title  •  No plate risk":"Street registration  •  Plate risk",22,180,22,legal?mint:warning,464);
        }
        if(b.state==invalid||b.state==checking){
            const bool check=b.state==checking;
            box(left,189,span,221,panel,12);
            type(check?"Checking vehicle…":"Delivery unavailable",40,251,32,check?ink:warning,432);
            type(check?"Checking registration and price.":b.condition,40,302,26,ink,432,0,false);
            rule(334);type("No order placed",40,380,25,muted,430,0,false);
        }else quote(b);
        if(b.actions){vehicleActions(b);return;}
        const bool ready=b.state==available&&b.focused;
        if(b.state==invalid||b.state==checking){
            action("Back to vehicles",mint);
            return;
        }
        const char* button=b.state==sending?"Request sent":b.state==preview?"Estimate only":
            b.state==funds?"Insufficient funds":b.focused?"Request":"Select Request";
        action(button,ready?mint:b.state==funds?warning:muted,ready);
        footer(b.state==sending?"Check the order in BuckMe":b.state==preview?"Premium orders are paused":
            !b.focused?"Move up to select Request":"Back to vehicles");
    }
    void draw(const Bill& b){
        box(0,0,width,height,page);
        header();
        if(b.state==picker&&b.list.opening){
            scooter(256,429,2.18);
            type("Loading vehicles…",256,576,30,ink,442,1);
        }else if(b.state==picker)selection(b);
        else if(b.state==refund||b.state==waiting)membership(b);
        else service(b);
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
