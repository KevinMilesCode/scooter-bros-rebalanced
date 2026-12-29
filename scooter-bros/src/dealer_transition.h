#pragma once

namespace transition {
using ui::Clock;
using namespace std::chrono_literals;

constexpr auto phoneHold=145ms, coverFull=475ms, revealAt=525ms, revealLength=175ms;
constexpr unsigned brandSize=384;

// The opening mark is rasterized once at entry. The renderer only moves and
// blends quads afterwards, including when the viewport changes size.
struct Brand {
    uint32_t rgba[brandSize*brandSize]{};
    bool ready=false;
} brand;

enum class Blend { none, page, gallery, photo };
Blend change(ui::Destination from,ui::Destination to){
    using ui::Page;
    if(from.page!=to.page)return Blend::page;
    if(from.row==to.row&&from.photo==to.photo)return Blend::none;
    if(to.page==Page::types||to.page==Page::sections)return Blend::gallery;
    if(to.page==Page::vehicles||to.page==Page::purchases)return Blend::photo;
    return Blend::none;
}

struct Motion {
    uint32_t previous=0;
    ui::Destination destination{};
    Clock::time_point changed{};
    Blend blend=Blend::none;
    uint64_t token=0, webToken=0;
    Clock::time_point opened{}, reveal{};
    uint32_t brandCanvas=0;
    bool brandTried=false, showedCover=false;
} motion;

struct Rect {float x,y,w,h;};

float fraction(Clock::duration now,Clock::duration from,Clock::duration to){
    using Seconds=std::chrono::duration<float>;
    return std::clamp(Seconds(now-from).count()/Seconds(to-from).count(),0.f,1.f);
}
float smooth(float t){return t*t*(3.f-2.f*t);}
float move(float a,float b,float t){return a+(b-a)*t;}

void prepare(){
    std::fill_n(brand.rgba,std::size(brand.rgba),0u);
    showroom::art::Surface frame(brand.rgba,brandSize,brandSize);
    if(!frame.ready())return;
    showroom::art::Page art(frame.ctx);
    // Keep the starting mark aligned with the group painted on the handset.
    invoice::cairo_scale(frame.ctx,brandSize/512.,brandSize/512.);
    invoice::cairo_translate(frame.ctx,0,-220);
    art.emblem(106,230,300);
    art.wordmark(81,557,308);
    art.box(235,649,42,2,showroom::art::cyan,1);
    art.text(showroom::art::strap,256,703,25,showroom::art::ink,445,
        showroom::art::Page::centered,false,false,20);
    if(!frame.finish())return;

    // The overlay takes straight RGBA, including the mark's antialiased edge.
    for(auto& pixel:brand.rgba){
        const auto alpha=pixel>>24;
        if(!alpha||alpha==255)continue;
        uint32_t straight=alpha<<24;
        for(unsigned shift:{0u,8u,16u}){
            const auto channel=(pixel>>shift)&255u;
            straight|=std::min(255u,(channel*255u+alpha/2u)/alpha)<<shift;
        }
        pixel=straight;
    }
    brand.ready=true;
}

void release(const pengvin_overlay_t& out,uint32_t& canvas){
    if(canvas)out.canvas_destroy(out.ctx,canvas);
    canvas=0;
}

void start(const pengvin_overlay_t& out,uint64_t token,Clock::time_point opened){
    release(out,motion.brandCanvas);
    release(out,motion.previous);
    motion={};
    motion.token=token;motion.opened=opened;
    ui::inputs.shown.store(0);
}
void stop(const pengvin_overlay_t& out){
    release(out,motion.brandCanvas);
    release(out,motion.previous);
    release(out,ui::texture.canvas);
    motion={};ui::texture.uploaded=0;ui::inputs.shown.store(0);
}

bool web(const pengvin_overlay_t& out,uint64_t token,Clock::time_point now){
    auto& web=ui::texture;
    std::unique_lock<std::mutex> lock(web.lock,std::try_to_lock);
    if(lock.owns_lock()&&web.token==token){
        if(!web.canvas)web.canvas=out.canvas_create(out.ctx,showroom::width,showroom::height);
        if(web.canvas&&web.uploaded!=web.stamp){
            const auto effect=change(motion.destination,web.destination);
            const bool animate=effect!=Blend::none&&motion.webToken==token&&out.push_clip&&out.pop_clip&&
                motion.reveal!=Clock::time_point{}&&now-motion.reveal>=revealLength;
            // Upload once per changed screen. Reuse the outgoing texture as
            // the next back buffer, including during rapid list scrolling.
            if(animate&&!motion.previous)
                motion.previous=out.canvas_create(out.ctx,showroom::width,showroom::height);
            auto upload=[&](uint32_t target){
                return out.canvas_update(out.ctx,target,reinterpret_cast<const uint8_t*>(web.rgba[web.index]),
                    sizeof web.rgba[0],showroom::width*4);
            };
            if(animate&&motion.previous&&upload(motion.previous)){
                std::swap(web.canvas,motion.previous);
                motion.changed=now;motion.blend=effect;
            }else{
                if(effect!=Blend::none)motion.blend=Blend::none;
                if(!upload(web.canvas))return motion.webToken==token;
            }
            motion.destination=web.destination;
            web.uploaded=web.stamp;
            motion.webToken=token;
        }
    }
    // A publishing tick may briefly hold the lock. Keep the last texture
    // for this opening on-screen until the new one is available.
    return web.canvas&&motion.webToken==token;
}

// Navigation and prices update immediately. Only the photo changes on
// list movement. A page change keeps the masthead and controls anchored.
bool outgoing(const pengvin_overlay_t& out,Clock::time_point now,Rect site,float scale){
    if(!motion.previous||motion.blend==Blend::none||!out.push_clip||!out.pop_clip)return false;
    const bool page=motion.blend==Blend::page;
    const float alpha=1.f-smooth(fraction(now-motion.changed,0ms,page?150ms:105ms));
    if(alpha<=0){motion.blend=Blend::none;return false;}
    using namespace showroom::art;
    const Rect region=page?Rect{0,98,showroom::width,547}:
        Rect{hero,photoY,screenRight-hero,motion.blend==Blend::photo?float(photoHeight):475.f};
    out.push_clip(out.ctx,site.x+region.x*scale,site.y+region.y*scale,region.w*scale,region.h*scale);
    const bool drawn=out.canvas_draw(out.ctx,motion.previous,site.x,site.y,site.w,site.h,1,1,1,alpha);
    out.pop_clip(out.ctx);
    if(!drawn){motion.blend=Blend::none;release(out,motion.previous);}
    return drawn&&page;
}

void paintMark(const pengvin_overlay_t& out,Rect r,float alpha){
    if(!brand.ready||alpha<=0)return;
    if(!motion.brandTried){
        motion.brandTried=true;
        motion.brandCanvas=out.canvas_create(out.ctx,brandSize,brandSize);
        if(motion.brandCanvas&&!out.canvas_update(out.ctx,motion.brandCanvas,
            reinterpret_cast<const uint8_t*>(brand.rgba),sizeof brand.rgba,brandSize*4))
            release(out,motion.brandCanvas);
    }
    if(motion.brandCanvas&&!out.canvas_draw(out.ctx,motion.brandCanvas,r.x,r.y,r.w,r.h,
        1,1,1,alpha))release(out,motion.brandCanvas);
}

void backdrop(const pengvin_overlay_t& out,float alpha){
    if(out.rect)out.rect(out.ctx,0,0,out.width,out.height,.026f,.057f,.097f,alpha,0);
}

void paintCover(const pengvin_overlay_t& out,Clock::duration elapsed,float reveal){
    // Seal the dark surface over the handset before moving the lockup so
    // the world-space logo cannot double up behind the moving one.
    const float growth=smooth(fraction(elapsed,phoneHold+42ms,coverFull));
    const float intake=smooth(fraction(elapsed,phoneHold,phoneHold+55ms));
    const float wide=smooth(fraction(elapsed,phoneHold+120ms,coverFull));
    const float w=out.width,h=out.height;
    const float phoneHeight=std::min(h*.65f,w*.76f);
    const float phoneWidth=phoneHeight*.57f;
    const float centerX=w*.5f+std::min(w*.23f,h*.335f);
    const float phoneX=centerX-phoneWidth*.5f,phoneY=h*.528f-phoneHeight*.5f;
    const Rect panel{
        move(phoneX,0,growth),move(phoneY,0,growth),
        move(phoneWidth,w,growth),move(phoneHeight,h,growth)
    };
    const float radius=phoneWidth*.086f*(1.f-growth);

    backdrop(out,intake*growth);
    if(out.rect)out.rect(out.ctx,panel.x,panel.y,panel.w,panel.h,.026f,.057f,.097f,intake,radius);
    if(wide>0&&out.size>=offsetof(pengvin_overlay_t,rect_gradient)+sizeof(out.rect_gradient)&&out.rect_gradient){
        const float a=wide*(1.f-reveal);
        const float colors[4][4]={
            {.071f,.164f,.251f,a*.70f},{.082f,.273f,.357f,a*.82f},
            {.046f,.103f,.174f,a*.79f},{.030f,.077f,.124f,a*.85f}
        };
        out.rect_gradient(out.ctx,panel.x+radius,panel.y+radius,panel.w-2.f*radius,
            panel.h-2.f*radius,colors);
    }
    if(out.outline&&growth<1.f){
        const float a=intake*(1.f-growth)*.43f;
        out.outline(out.ctx,panel.x,panel.y,panel.w,panel.h,.32f,.80f,.86f,a,radius,1.5f);
    }
    if(out.line&&wide>0){
        const float a=wide*(1.f-reveal);
        const float x=panel.x,y=panel.y,pw=panel.w,ph=panel.h;
        out.line(out.ctx,x+pw*.06f,y+ph*.77f,x+pw*.48f,y+ph*.53f,.27f,.73f,.86f,a*.23f,1.f);
        out.line(out.ctx,x+pw*.09f,y+ph*.81f,x+pw*.64f,y+ph*.52f,.27f,.73f,.86f,a*.13f,1.f);
        out.line(out.ctx,x+pw*.53f,y+ph*.50f,x+pw*.92f,y+ph*.28f,.32f,.84f,.92f,a*.24f,1.f);
        out.line(out.ctx,x+pw*.63f,y+ph*.48f,x+pw*.96f,y+ph*.30f,.32f,.84f,.92f,a*.13f,1.f);
    }

    const float mark=std::min(w*.51f,h*.58f);
    const float logoW=move(phoneWidth,mark,growth);
    const float logoH=move(phoneHeight*.5f,mark,growth);
    const float x=move(phoneX,(w-mark)*.5f,growth);
    const float y=move(phoneY+phoneHeight*(220.f/1024.f),(h-mark)*.5f,growth);
    const float markOut=smooth(std::min(1.f,reveal*1.7f));
    paintMark(out,{x,y,logoW,logoH},intake*(1.f-markOut));
}
} // namespace transition

void prepareTransition(){transition::prepare();}

void overlay(uintptr_t,const pengvin_overlay_t* out){
    using namespace transition;
    constexpr auto need=offsetof(pengvin_overlay_t,canvas_destroy)+sizeof(out->canvas_destroy);
    if(!out||out->size<need||!out->canvas_create||!out->canvas_update||!out->canvas_draw||
       !out->canvas_destroy)return;

    const auto token=ui::inputs.opened.load();
    if(!token){
        if(motion.token||ui::texture.canvas)stop(*out);
        return;
    }
    if(!(out->width>0&&out->height>0))return;
    if(motion.token!=token){
        Clock::time_point opened{};
        {
            std::lock_guard<std::mutex> lock(ui::inputs.lock);
            if(ui::inputs.opened.load()!=token)return;
            opened=ui::inputs.start;
        }
        start(*out,token,opened);
    }

    const auto now=Clock::now();
    const auto elapsed=now-motion.opened;
    if(elapsed<phoneHold)return; // First show the real, branded handset.

    // Preload the latest website frame while the cover is expanding.
    const bool webReady=elapsed>=phoneHold+110ms&&web(*out,token,now);
    if(webReady&&motion.reveal==Clock::time_point{}){
        const auto onTime=motion.opened+revealAt;
        motion.reveal=motion.showedCover?std::max(now,onTime):onTime;
    }
    const float show=webReady?smooth(fraction(now-motion.reveal,0ms,revealLength)):0.f;
    if(ui::inputs.opened.load()!=token)return;

    if(show<1.f){
        motion.showedCover=true;
        paintCover(*out,elapsed,show);
    }else{
        release(*out,motion.brandCanvas);
        backdrop(*out,1.f);
    }
    if(show<=0.f)return;

    const float fit=std::min(out->width/showroom::width,out->height/showroom::height);
    const float w=showroom::width*fit,h=showroom::height*fit;
    if(out->canvas_draw(out->ctx,ui::texture.canvas,(out->width-w)*.5f,(out->height-h)*.5f,
        w,h,1,1,1,show)){
        const bool changing=show>=1.f&&outgoing(*out,now,{(out->width-w)*.5f,(out->height-h)*.5f,w,h},fit);
        const auto page=motion.destination.page;
        const bool reviewing=page==ui::Page::buy||page==ui::Page::sell;
        if(show>=1.f&&ui::inputs.opened.load()==token&&!(changing&&reviewing))
            ui::inputs.shown.store(ui::texture.uploaded);
    }else{
        ui::inputs.shown.store(0);
        release(*out,ui::texture.canvas);
        release(*out,motion.previous);motion.blend=Blend::none;
        motion.webToken=0;ui::texture.uploaded=0;
        motion.reveal={};motion.brandTried=motion.brandCanvas!=0;
    }
}
