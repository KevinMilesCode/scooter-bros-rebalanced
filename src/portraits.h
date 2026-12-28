#pragma once
#include "ttpf.h"
#include <condition_variable>
#include <memory>
#include <mutex>
#include <pthread.h>
#include <iconv.h>

// Read the selected vehicle's studio portrait from this player's title.
// Nothing is exported or written to the game's files. The worker owns
// the index and decoder. The script thread only takes a cache reference.
namespace portraits {
struct Key {uint64_t id,texture;};
#include "portrait_ids.h"
inline uint64_t key(uint64_t model){
    auto end=cars+sizeof cars/sizeof *cars;
    auto it=std::lower_bound(cars,end,model,[](Key k,uint64_t v){return k.id<v;});
    return it!=end&&it->id==model?it->texture:0;
}
using Picture=std::shared_ptr<const ttpf::Picture>;
class Cache {
    struct Entry {uint64_t texture=0,seen=0; Picture picture;};
    std::mutex lock;
    std::condition_variable cv;
    pthread_t worker{};
    std::wstring path;
    Entry slots[12]{};
    uint64_t clock=0,wanted=0,busy=0;
    // A small look-ahead queue uses the existing worker and cache.
    // A newly highlighted model always has priority over its neighbors.
    uint64_t ahead[4]{};
    unsigned queued=0;
    bool stopping=false,started=false;
    void load(){
        bool open=ttpf::open(path,nullptr);
        for(;;){
            std::unique_lock<std::mutex> guard(lock);
            cv.wait(guard,[this](){return stopping||wanted||queued;});
            if(stopping)break;
            busy=wanted?wanted:ahead[--queued];wanted=0;
            const auto texture=busy;
            bool cached=false;
            for(auto& s:slots)if(s.texture==texture){cached=true;break;}
            if(cached){busy=0;continue;}
            guard.unlock();
            auto photo=std::make_shared<ttpf::Picture>();
            if(!open||!ttpf::decode(texture,photo.get(),1,nullptr)||photo->width<32||photo->width>2048||
               photo->height<32||photo->height>1024||photo->bgra.size()!=size_t(photo->width*photo->height))
                photo.reset();
            if(photo)for(auto& px:photo->bgra)
                px=0xff000000|((px&255)<<16)|(px&0xff00)|((px>>16)&255);
            guard.lock();
            auto* dest=&slots[0];
            for(auto& s:slots)if(s.seen<dest->seen)dest=&s;
            *dest={texture,++clock,std::move(photo)};
            busy=0;
        }
        ttpf::close();
    }
public:
    void start(pengvin_utf8_t root){
        if(started||!root.data||!root.len||root.len>4096)return;
        iconv_t codec=iconv_open("WCHAR_T","UTF-8");
        if(codec==iconv_t(-1))return;
        std::string utf8(reinterpret_cast<const char*>(root.data),root.len);
        path.resize(root.len);
        char *in=utf8.data(),*out=reinterpret_cast<char*>(path.data());
        size_t input=utf8.size(),output=path.size()*sizeof(wchar_t);
        const auto converted=iconv(codec,&in,&input,&out,&output);
        iconv_close(codec);
        if(converted==size_t(-1)||input){path.clear();return;}
        path.resize(path.size()-output/sizeof(wchar_t));
        if(path.empty()||path[0]!='/')return;
        path+=L"/data/ttdb/ui/ttdb_ui.ttpf";
    }
    void warm(){
        if(started||path.empty())return;
        started=!pthread_create(&worker,nullptr,[](void* p)->void*{
            static_cast<Cache*>(p)->load();return nullptr;
        },this);
        if(!started)path.clear();
    }
    void neighbors(const uint64_t* models,unsigned n){
        if(!started)return;
        std::lock_guard<std::mutex> guard(lock);
        queued=0;
        while(n&&queued<4){
            auto t=key(models[--n]);
            if(!t||busy==t||wanted==t)continue;
            bool cached=false;
            for(auto& s:slots)if(s.texture==t){cached=true;break;}
            if(!cached)ahead[queued++]=t;
        }
        if(queued)cv.notify_one();
    }
    Picture get(uint64_t model){
        const auto texture=key(model);
        if(path.empty()||!texture)return {};
        warm();
        if(!started)return {};
        std::lock_guard<std::mutex> guard(lock);
        for(auto& s:slots)if(s.texture==texture){s.seen=++clock;return s.picture;}
        if(texture!=busy&&texture!=wanted){wanted=texture;cv.notify_one();}
        return {};
    }
    void stop(){
        if(started){
            {std::lock_guard<std::mutex> guard(lock);stopping=true;}
            cv.notify_one();
            pthread_join(worker,nullptr);
        }
        for(auto& e:slots)e={};
        stopping=started=false;path.clear();busy=wanted=clock=queued=0;
    }
    ~Cache(){stop();}
};
inline Cache cache;
}
