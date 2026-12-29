#pragma once
#include "dealer_options.h"
#include "dealer_loyalty.h"
#include "dealer_specs.h"

// Render Carma into the full-screen draw2d texture. The target
// and the title's decoded portraits use the same RGBA packing as invoice.
namespace showroom {
inline constexpr int width=1280,height=720,iconSize=128;

enum class Receipt {none,checking,paid,credited,attention};
struct View {
    Receipt receipt=Receipt::none;
    const char *heading="", *trail="", *category="", *model="", *notice="", *action="";
    const char *labels[7]{}, *values[7]{};
    unsigned selected=0,top=0,count=0;
    int balance=-1,price=0,buyback=0,spaces=-1;
    bool pad=false,alert=false;
    invoice::Photo photo{};
    int finish=-1,original=0;
    uint64_t spend=0;bool accountReady=false;
    const dealer::Specs* specs=nullptr;
    bool checkout=false,listing=false;
    unsigned features=0,groupSize=0;
    invoice::Photo samples[3]{};
    const char* names[3]{};
    int totals[3]{};
};

namespace art {
using namespace invoice;

extern "C" {
struct pattern;
struct Matrix {double xx,yx,xy,yy,x0,y0;};
surface* cairo_image_surface_create(int,int,int);
pattern* cairo_pattern_create_linear(double,double,double,double);
pattern* cairo_pattern_create_radial(double,double,double,double,double,double);
void cairo_pattern_add_color_stop_rgba(pattern*,double,double,double,double,double);
void cairo_pattern_destroy(pattern*);
void cairo_set_source(cairo*,pattern*);
pattern* cairo_get_source(cairo*);
void cairo_pattern_set_extend(pattern*,int);
void cairo_curve_to(cairo*,double,double,double,double,double,double);
void cairo_set_line_cap(cairo*,int);
void cairo_set_fill_rule(cairo*,int);
void cairo_fill_preserve(cairo*);
void cairo_transform(cairo*,const Matrix*);
void cairo_set_source_rgba(cairo*,double,double,double,double);
}

constexpr Pixel deep=0x081423, navy=0x10263b, ink=0xf3faff, mist=0xa9c2d5;
constexpr Pixel border=0x2b475c, cyan=0x62f5ed, pale=0xcaffff, mint=0xa1f4f0;
constexpr Pixel warning=0xffc7a3;
constexpr const char* strap="A clean record. For your car.";
constexpr double turn=6.283185307179586;
constexpr int screenLeft=48, screenRight=1232, side=390, hero=468, photoY=157, photoHeight=386;
constexpr int listY=224,rowHeight=54,footerY=649;

bool has(const char* s){return s&&*s;}

struct Surface {
    surface* target;
    cairo* ctx;
    Surface(Pixel* data,int w,int h):
        target(cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(data),0,w,h,w*4)),
        ctx(cairo_create(target)){}
    ~Surface(){cairo_destroy(ctx);cairo_surface_destroy(target);}
    bool ready()const{return !cairo_status(ctx)&&!cairo_surface_status(target);}
    bool finish()const{cairo_surface_flush(target);return ready();}
    Surface(const Surface&)=delete;
    Surface& operator=(const Surface&)=delete;
};

struct Page : Canvas {
    explicit Page(cairo* context){c=context;}

    void stop(pattern* ramp,double at,Pixel rgb,double opacity=1){
        cairo_pattern_add_color_stop_rgba(ramp,at,(rgb&255)/255.,((rgb>>8)&255)/255.,
            (rgb>>16)/255.,opacity);
    }
    void gradient(double x,double y,double w,double h,Pixel start,Pixel end,bool across=false){
        auto* ramp=cairo_pattern_create_linear(x,y,x+(across?w:0),y+(across?0:h));
        stop(ramp,0,start);stop(ramp,1,end);
        cairo_set_source(c,ramp);
        cairo_rectangle(c,x,y,w,h);cairo_fill(c);
        cairo_pattern_destroy(ramp);
    }
    void shade(double x,double y,double w,double h,Pixel rgb,double start,double end){
        auto* ramp=cairo_pattern_create_linear(x,y,x,y+h);
        stop(ramp,0,rgb,start);stop(ramp,1,rgb,end);
        cairo_set_source(c,ramp);
        cairo_rectangle(c,x,y,w,h);cairo_fill(c);
        cairo_pattern_destroy(ramp);
    }
    void tint(Pixel rgb,double alpha){
        cairo_set_source_rgba(c,(rgb&255)/255.,((rgb>>8)&255)/255.,(rgb>>16)/255.,alpha);
    }
    void glow(double x,double y,double radius,Pixel rgb,double alpha){
        auto* light=cairo_pattern_create_radial(x,y,0,x,y,radius);
        stop(light,0,rgb,alpha);stop(light,.46,rgb,alpha*.5);stop(light,1,rgb,0);
        cairo_set_source(c,light);
        cairo_arc(c,x,y,radius,0,turn);cairo_fill(c);cairo_pattern_destroy(light);
    }
    void oval(double x,double y,double rx,double ry,double angle=0,double start=0,double end=turn){
        cairo_save(c);
        cairo_translate(c,x,y);cairo_rotate(c,angle);cairo_scale(c,rx,ry);
        cairo_arc(c,0,0,1,start,end);cairo_restore(c);
    }
    void ring(double x,double y,double rx,double ry,double angle,double width,Pixel rgb,double alpha=1){
        tint(rgb,alpha);cairo_set_line_width(c,width);oval(x,y,rx,ry,angle);cairo_stroke(c);
    }
    void point(double x,double y){cairo_move_to(c,x,y);}
    void line(double x,double y){cairo_line_to(c,x,y);}
    void curve(double a,double b,double d,double e,double x,double y){
        cairo_curve_to(c,a,b,d,e,x,y);
    }
    void close(){cairo_close_path(c);cairo_fill(c);}
    void clip(double x,double y,double w,double h){
        cairo_rectangle(c,x,y,w,h);cairo_clip(c);
    }

    void font(double size,bool bold,bool display=false,bool slant=false){
        cairo_select_font_face(c,display?"Montserrat ExtraBold":bold?"Montserrat":"Montserrat Medium",
            slant?1:0,bold&&!display?1:0);
        cairo_set_font_size(c,size);
    }
    double advance(const char* s){
        Metrics m{};cairo_text_extents(c,s,&m);return m.xAdvance;
    }
    enum Align { fromLeft, centered, fromRight };
    void text(const char* s,double x,double y,double size,Pixel rgb,double max,
              Align align=fromLeft,bool bold=false,bool display=false,double minimum=16){
        if(!has(s)||max<=0)return;
        font(size,bold,display);
        double span=advance(s);
        const double lower=std::min(size,minimum);
        // Hinted glyph advances can still overshoot after the first resize.
        while(span>max&&size>lower){
            size=std::max(lower,std::min(size-.5,size*max/span));
            cairo_set_font_size(c,size);
            span=advance(s);
        }
        char shortText[160]{};
        if(span>max){
            // Keep long custom names legible and cut only at a UTF-8 boundary.
            const auto prefixWidth=[&](size_t n){
                while(n&&(static_cast<unsigned char>(s[n])&0xc0)==0x80)--n;
                std::memcpy(shortText,s,n);
                std::memcpy(shortText+n,"…",4);
                return advance(shortText);
            };
            size_t first=0,last=std::min(std::strlen(s),sizeof shortText-4);
            while(first<last){
                const size_t mid=first+(last-first+1)/2;
                if(prefixWidth(mid)<=max)first=mid;
                else last=mid-1;
            }
            span=prefixWidth(first);
            if(span>max)return;
            s=shortText;
        }
        color(rgb);
        point(x-align*span*.5,y);cairo_show_text(c,s);cairo_new_path(c);
    }
    void spaced(const char* s,double x,double y,double size,double gap,Pixel rgb,bool rightAligned=false){
        font(size,true);
        if(rightAligned)x-=advance(s)+gap*(std::strlen(s)-1);
        color(rgb);
        for(;*s;++s){
            const char letter[]{*s,0};
            point(x,y);cairo_show_text(c,letter);
            x+=advance(letter)+gap;
        }
        cairo_new_path(c);
    }
    void emblem(double x,double y,double size){
        cairo_save(c);
        cairo_translate(c,x,y);cairo_scale(c,size/112,size/112);
        cairo_set_line_cap(c,1);

        ring(60,22,31,8,-.29,5.2,pale);
        tint(0x69ddea,.46);cairo_set_line_width(c,1.7);
        oval(60,22,31,8,-.29,.2,2.9);cairo_stroke(c);

        auto* rubber=cairo_pattern_create_linear(27,31,73,101);
        stop(rubber,0,0xedffff);stop(rubber,.52,0x84fbf4);stop(rubber,1,0x2dc9e7);
        cairo_set_source(c,rubber);cairo_set_line_width(c,14.2);
        cairo_arc(c,54,66,33,.76,5.52);cairo_stroke(c);
        cairo_pattern_destroy(rubber);

        color(0x42b9d1);cairo_set_line_width(c,4);
        point(33,58);line(53,66);line(56,86);cairo_stroke(c);
        circle(54,66,6.5,pale);
        circle(54,66,2.5,0x3a9ab1);
        cairo_restore(c);
    }
    void letterA(){
        point(36,10);line(36,6);line(49,6);line(49,49);line(36,49);line(36,45);
        curve(27,53,12,52,6,44);curve(-1,36,-1,22,5,14);curve(12,4,28,2,36,10);
        cairo_close_path(c);
        point(36,28);curve(36,21,31,17,25,17);curve(19,17,15,22,15,28);
        curve(15,35,19,39,25,39);curve(31,39,36,35,36,28);cairo_close_path(c);
    }
    void wordmark(double x,double y,double w){
        cairo_save(c);
        cairo_translate(c,x,y);cairo_scale(c,w/253,w/253);
        const Matrix slope{1,0,-.235,1,12,0};
        cairo_transform(c,&slope);
        cairo_set_fill_rule(c,1); // even-odd counters in the two a's
        color(ink);
        point(45,12);line(35,21);
        curve(32,17,28,16,24,16);curve(17,16,14,20,14,28);
        curve(14,35,18,39,24,39);curve(29,39,33,37,36,34);line(45,43);
        curve(39,49,32,51,23,51);curve(9,51,0,41,0,28);
        curve(0,14,10,4,23,4);curve(32,4,39,7,45,12);cairo_close_path(c);

        cairo_translate(c,47,0);letterA();
        cairo_translate(c,56,0);
        point(0,6);line(13,6);line(13,12);
        curve(18,6,25,4,34,5);line(34,18);curve(22,17,14,22,14,33);
        line(14,49);line(0,49);cairo_close_path(c);

        cairo_translate(c,39,0);
        point(0,6);line(13,6);line(13,11);curve(22,2,37,2,44,13);
        curve(54,2,69,2,75,12);curve(78,17,79,21,79,27);
        line(79,49);line(65,49);line(65,26);curve(65,20,62,17,57,17);
        curve(51,17,47,21,47,28);line(47,49);line(33,49);line(33,26);
        curve(33,20,30,17,25,17);curve(18,17,14,21,14,28);
        line(14,49);line(0,49);cairo_close_path(c);

        cairo_translate(c,85,0);letterA();
        cairo_fill(c);cairo_restore(c);
    }
#include "showroom_coast.inc"
    void chevron(int x,int y,Pixel rgb,int half){
        color(rgb);cairo_set_line_width(c,2);cairo_set_line_cap(c,1);
        point(x-half,y-half);line(x,y);line(x-half,y+half);cairo_stroke(c);
    }
    void wheel(double x,double y,double size){
        cairo_save(c);
        cairo_translate(c,x,y);cairo_scale(c,size/40,size/40);
        circle(3,2,40,0x050e17);
        circle(0,0,37,0x102537);
        circle(0,0,31,0x284c65);
        circle(0,0,26,0x0d2032);
        for(int n=0;n<5;++n){
            cairo_save(c);cairo_rotate(c,n*turn/5);
            color(0x41738b);
            point(-6,0);line(6,0);line(4,-26);line(-1,-26);close();
            cairo_restore(c);
        }
        circle(0,0,10,0x6babbc);
        circle(0,0,5,0x1d3d54);
        tint(0x75c5d6,.8);cairo_set_line_width(c,1.6);
        cairo_arc(c,0,0,30,3.45,5.75);cairo_stroke(c);
        cairo_restore(c);
    }
    void body(){
        point(92,237);
        curve(102,222,118,215,150,209);line(204,196);line(249,167);
        curve(286,141,317,137,351,137);line(401,137);
        curve(433,138,456,153,479,169);line(515,192);line(593,198);
        curve(628,201,657,213,671,227);line(677,250);line(659,269);
        line(614,279);line(549,281);
        curve(549,253,533,233,507,232);curve(479,231,459,252,457,278);
        line(230,269);curve(231,247,211,230,188,230);
        curve(164,230,144,247,143,266);line(107,261);line(92,249);
        cairo_close_path(c);
    }
    void sportsCar(){
        tint(0x020a13,.81);oval(387,286,301,28,-.015);cairo_fill(c);
        ring(391,285,294,29,-.015,1.5,0x69effe,.24);
        tint(0x167b9a,.29);oval(438,283,227,14);cairo_fill(c);
        circle(629,262,27,0x05101a);
        wheel(187,262,35);wheel(505,269,42);

        auto* metal=cairo_pattern_create_linear(303,146,339,279);
        stop(metal,0,0x83bec8);stop(metal,.34,0x4f809b);
        stop(metal,.60,0x284d69);stop(metal,1,0x102137);
        cairo_set_source(c,metal);body();cairo_fill_preserve(c);cairo_pattern_destroy(metal);
        tint(0x90d9e7,.68);cairo_set_line_width(c,1.7);cairo_stroke(c);

        color(0x2d5772);
        point(493,199);line(592,201);curve(620,203,650,214,668,225);
        line(632,227);line(570,222);line(517,219);close();
        color(0x142c45);
        point(549,230);line(633,237);line(671,232);line(676,250);
        line(657,267);line(613,273);line(550,273);curve(548,257,543,249,537,242);close();
        color(0x091725);
        point(559,239);line(630,247);line(660,241);line(653,253);
        line(626,260);line(567,257);close();

        auto* glass=cairo_pattern_create_linear(283,146,336,194);
        stop(glass,0,0x263e55);stop(glass,.58,0x14263b);stop(glass,1,0x0b1729);
        cairo_set_source(c,glass);
        point(220,197);line(269,164);curve(282,155,295,151,311,149);
        line(306,193);close();
        cairo_set_source(c,glass);
        point(317,148);curve(343,145,371,145,396,146);
        curve(417,147,440,157,458,170);line(478,188);line(313,192);close();
        cairo_pattern_destroy(glass);

        color(0x456980);
        point(421,148);curve(444,153,462,165,477,174);
        line(511,193);line(484,191);curve(461,170,440,156,421,148);close();
        tint(0x9cdded,.72);cairo_set_line_width(c,1.3);
        point(222,197);line(269,164);curve(287,152,306,149,329,147);
        curve(371,143,409,144,420,148);cairo_stroke(c);
        tint(0x72b4cb,.45);point(386,147);line(389,190);cairo_stroke(c);

        tint(0xa7e8f0,.57);cairo_set_line_width(c,1.5);
        point(141,218);curve(187,208,206,208,247,205);line(483,197);line(547,206);cairo_stroke(c);
        tint(0x69cffe,.49);cairo_set_line_width(c,1.4);
        point(229,231);curve(263,237,320,240,402,236);
        curve(430,234,448,231,465,224);cairo_stroke(c);
        tint(0x132b42,.8);cairo_set_line_width(c,1.7);
        point(306,199);curve(294,214,294,238,301,259);
        line(428,262);curve(444,252,459,242,471,218);line(462,192);cairo_stroke(c);
        stroke(420,208,438,207,2,0x78a6bc);
        stroke(250,263,437,269,2,0x3c7797);

        tint(0x3fceef,.2);cairo_set_line_width(c,10);cairo_set_line_cap(c,1);
        point(541,214);line(624,221);line(651,229);cairo_stroke(c);
        color(0x9effff);cairo_set_line_width(c,3);
        point(541,214);line(624,221);line(651,229);cairo_stroke(c);
        stroke(97,235,118,229,3,0x8cdbeb);
        stroke(562,267,617,270,2,0x4d91aa);
    }
    void illustration(double x,double y){
        cairo_save(c);
        cairo_translate(c,x,y);
        clip(0,0,764,386);
        gradient(0,0,764,386,0x0a1a2e,0x153951,true);
        glow(420,132,329,0x1b9ec8,.32);
        glow(593,158,227,0x3df6ea,.14);

        tint(0x64cce3,.17);cairo_set_line_width(c,1);
        point(0,242);line(764,220);cairo_stroke(c);
        shade(0,242,764,144,0x030e1c,.06,.87);

        tint(0x227793,.26);
        point(-46,361);curve(205,310,399,284,733,254);
        curve(469,300,290,339,163,386);line(-46,386);close();
        tint(0x71ecfe,.18);cairo_set_line_width(c,1.35);
        point(-8,362);curve(245,313,424,283,711,254);cairo_stroke(c);
        point(103,386);curve(241,336,402,305,702,265);cairo_stroke(c);
        tint(0x5eddeb,.12);cairo_set_line_width(c,1);
        point(466,385);curve(561,339,665,311,786,291);cairo_stroke(c);

        ring(392,145,266,81,-.202,26,0x22abd2,.075);
        ring(392,145,266,81,-.202,12,0x61f6fc,.10);
        ring(392,145,266,81,-.202,2.3,0x66e4f6,.56);
        tint(0xc9ffff,.92);cairo_set_line_width(c,3.6);cairo_set_line_cap(c,1);
        oval(392,145,266,81,-.202,3.57,6.53);cairo_stroke(c);
        glow(614,91,67,0x71ffff,.27);
        tint(0x80f5fb,.48);cairo_set_line_width(c,1.15);
        oval(392,145,283,93,-.202,3.68,4.35);cairo_stroke(c);

        sportsCar();
        cairo_restore(c);
    }
    void artwork(){
        // Reuse the artwork when a selected car has no decoded portrait yet.
        struct Artwork {
            surface* source=cairo_image_surface_create(0,screenRight-hero,photoHeight);
            bool ready=false;
            Artwork(){
                auto* painter=cairo_create(source);
                if(!cairo_status(painter))Page(painter).illustration(0,0);
                ready=!cairo_status(painter)&&!cairo_surface_status(source);
                cairo_destroy(painter);
            }
            ~Artwork(){cairo_surface_destroy(source);}
        };
        static const Artwork cover;
        if(!cover.ready){illustration(hero,photoY);return;}
        cairo_save(c);
        clip(hero,photoY,screenRight-hero,photoHeight);
        cairo_set_source_surface(c,cover.source,hero,photoY);
        cairo_paint(c);cairo_restore(c);
    }
    bool studio(Photo p){
        if(!p.pixels||p.w<1||p.h<1||p.w>4096||p.h>4096)return false;
        auto* source=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(p.pixels),0,
            p.w,p.h,p.w*4);
        if(cairo_surface_status(source)){
            cairo_surface_destroy(source);
            return false;
        }

        constexpr double frameWidth=screenRight-hero;
        // Cover only when the crop is small. Keep tall/classic studio shots
        // intact on a matte so tires and bodywork stay visible.
        const double fit=std::min(frameWidth/p.w,double(photoHeight)/p.h);
        const double cover=std::max(frameWidth/p.w,double(photoHeight)/p.h);
        const bool fill=cover<=fit*1.24;
        const double scale=fill?cover:fit;
        const double w=scale*p.w,h=scale*p.h;
        if(!fill)box(hero,photoY,frameWidth,photoHeight,navy);
        cairo_save(c);
        clip(hero,photoY,frameWidth,photoHeight);
        clip(hero+(frameWidth-w)*.5,photoY+(photoHeight-h)*.5,w,h);
        cairo_translate(c,hero+(frameWidth-w)*.5,photoY+(photoHeight-h)*.5);
        cairo_scale(c,scale,scale);
        cairo_set_source_surface(c,source,0,0);
        cairo_pattern_set_extend(cairo_get_source(c),3); // CAIRO_EXTEND_PAD
        cairo_paint(c);cairo_restore(c);cairo_surface_destroy(source);
        return true;
    }
    void descriptor(const char* label,const char* value,int x,int limit){
        text(label,x,577,15,bodyInk,limit,fromRight,true,false,14);
        text(value,x,613,27,teal,limit,fromRight,true);
    }
#include "showroom_gallery.inc"
#include "showroom_detail.inc"
    void highlight(const View& v){
        if(!studio(v.photo)){
            artwork();
            if(has(v.model)){
                shade(hero,photoY+302,screenRight-hero,84,deep,0,.86);
                text("Vehicle preview unavailable",hero+18,photoY+359,16,ink,screenRight-hero-36);
            }
        }

        box(hero,photoY,screenRight-hero,1,ruleInk);
        box(hero,photoY,42,3,teal);
        box(hero,photoY+photoHeight,screenRight-hero,1,ruleInk);
        box(screenRight-23,photoY+photoHeight-1,23,2,0x327185);

        if(v.original&&v.listing){
            const bool locked=v.spend<carma::threshold;
            box(screenRight-232,photoY+15,217,36,deep,18);
            text(locked?"Premium required":"Member price",screenRight-124,photoY+39,16,
                 0xffd894,198,centered,true);
        }
        if(v.specs&&v.listing){
            const auto& s=*v.specs;
            char capacity[60];
            if(s.stow)std::snprintf(capacity,sizeof capacity,"%u seats    /    %u stow slots",s.seats,s.stow);
            else std::snprintf(capacity,sizeof capacity,"%u %s    /    No stow space",s.seats,s.seats==1?"seat":"seats");
            font(16,true);
            box(hero+15,photoY+15,advance(capacity)+30,36,deep,18);
            text(capacity,hero+30,photoY+39,16,ink,350,fromLeft,true);
        }else if(v.specs){finishPicker(v);return;}
        if(v.checkout&&v.photo.pixels)text("Sample photo",screenRight-15,photoY+28,15,deep,203,fromRight,true);
        int next=screenRight;
        if(v.buyback>0){
            descriptor("Undamaged buyback",Dollars(unsigned(v.buyback)).s,next,162);
            next-=168;box(next,565,1,51,ruleInk);next-=18;
        }
        if(v.price>0){
            descriptor(v.original?"Member total":!v.buyback?"Original cost":"Price incl. tax",Dollars(unsigned(v.price)).s,next,165);
            next-=168;box(next,565,1,51,ruleInk);next-=19;
        }
        if(v.receipt==Receipt::paid||v.receipt==Receipt::credited){
            const bool bought=v.receipt==Receipt::paid;
            descriptor(bought?"Amount paid":"Amount received",v.values[0],next,185);
            next-=192;box(next,565,1,51,ruleInk);next-=19;
        }
        if(has(v.model)){
            if(v.finish>=0){
                const auto& paint=dealer::finishes[v.finish];
                char finish[75];
                std::snprintf(finish,sizeof finish,"%s%s",paint.name,
                    v.receipt==Receipt::checking||v.receipt==Receipt::attention?"":"   /   Clean title");
                if(paint.item){
                    box(hero,562,15,15,paint.rgb,7.5);ring(hero+7.5,569.5,7.5,7.5,0,1,dark,.5);
                }
                text(finish,hero+(paint.item?23:0),575,16,teal,next-hero-23,fromLeft,true);
            }else text(v.category,hero,575,15,teal,next-hero,fromLeft,true);
            text(v.model,hero,614,37,dark,next-hero,fromLeft,true,true,24);
        }else if(has(v.category)){
            text(v.category,hero,613,37,dark,next-hero,fromLeft,true,true,24);
        }

    }

    void key(const char* name,int x,int y,int w,bool primary,bool pad=false){
        const Pixel fill=primary?cyan:0x293b49;
        box(x,y,w,28,fill,pad?14:5);
        text(name,x+w*.5,y+20,16,primary?deep:ink,w-8,centered,true,false,14);
    }
    void footer(const View& v){
        box(0,footerY,width,height-footerY,deep);
        box(0,footerY,width,2,0x163b4b);
        const bool confirm=has(v.action)&&std::strcmp(v.action,"Back")!=0;
        int edge=screenRight;
        if(confirm){
            font(18,true);
            const int textWidth=std::max(46,std::min(218,int(advance(v.action)+1)));
            text(v.action,edge,693,18,ink,textWidth,fromRight,true);
            edge-=textWidth+11;
            const int keyWidth=v.pad?29:65;
            key(v.pad?"A":"Enter",edge-keyWidth,673,keyWidth,true,v.pad);
            edge-=keyWidth+23;
        }
        text("Back",edge,693,18,ink,51,fromRight,true);
        edge-=53;
        const int backWidth=v.pad?29:51;
        key(v.pad?"B":"Esc",edge-backWidth,673,backWidth,false,v.pad);
        edge-=backWidth+20;
        if(v.specs&&!v.listing){
            text("Paint",edge,693,18,ink,67,fromRight,true);
            edge-=63;
            key(v.pad?"D-pad":"←  →",edge-64,673,64,false);
            edge-=80;
        }else if(rows(v)>1&&v.receipt==Receipt::none){
            const int moveWidth=v.pad?64:58;
            key(v.pad?"D-pad":"↑  ↓",edge-moveWidth,673,moveWidth,false);
            edge-=moveWidth+17;
        }
        if(has(v.notice)){
            if(v.alert)box(screenLeft,675,3,25,warning,1);
            const int x=screenLeft+(v.alert?13:0);
            text(v.notice,x,693,17,v.alert?warning:ink,edge-x,fromLeft,v.alert,false,15);
        }
    }
    void screen(const View& v){
        box(0,0,width,height,paper);
        masthead(v);
        if(v.specs&&!v.listing)detail(v);
        else if(v.receipt!=Receipt::none)receipt(v);
        else if(v.checkout)orderSummary(v);
        else browse(v);
        if(v.features)gallery(v);
        else highlight(v);
        footer(v);
    }
    void tile(){
        cairo_arc(c,iconSize/2.,iconSize/2.,iconSize/2.-1,0,turn);
        cairo_clip(c);
        gradient(0,0,iconSize,iconSize,0x193f5a,deep);
        glow(64,40,79,0x26a9d0,.23);
        ring(64,64,61,61,0,1.15,0x61d9e9,.34);
        emblem(0,0,128);
    }
    void launch(){
        gradient(0,0,512,1024,0x15344d,deep);
        glow(262,417,326,0x18a3cd,.32);
        ring(253,408,323,113,-.21,32,0x25cfe2,.035);
        ring(253,408,323,113,-.21,1.7,0x4bcde1,.25);
        ring(253,408,354,138,-.21,1.05,0x58dde4,.14);
        emblem(106,230,300);
        wordmark(81,557,308);
        box(235,649,42,2,cyan,1);
        text(strap,256,703,25,ink,445,centered,false,false,20);
    }
};
} // namespace art

inline bool render(const View& view,uint32_t* rgba){
    if(!rgba)return false;
    art::Surface frame(rgba,width,height);
    if(!frame.ready())return false;
    art::Page(frame.ctx).screen(view);
    return frame.finish();
}

inline bool icon(uint32_t* rgba){
    if(!rgba)return false;
    std::fill_n(rgba,iconSize*iconSize,0u);
    art::Surface frame(rgba,iconSize,iconSize);
    if(!frame.ready())return false;
    art::Page(frame.ctx).tile();
    if(!frame.finish())return false;
    // Cairo stores premultiplied pixels. The phone expects straight RGBA.
    for(int i=0;i<iconSize*iconSize;++i){
        auto& pixel=rgba[i];
        const unsigned alpha=pixel>>24;
        if(!alpha||alpha==255)continue;
        uint32_t straight=alpha<<24;
        for(unsigned shift:{0u,8u,16u}){
            const unsigned channel=(pixel>>shift)&255;
            straight|=std::min(255u,(channel*255u+alpha/2u)/alpha)<<shift;
        }
        pixel=straight;
    }
    return true;
}
} // namespace showroom
