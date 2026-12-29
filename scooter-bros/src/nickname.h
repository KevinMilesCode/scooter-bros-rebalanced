#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

// A nickname is display data only. Never retain a pointer to an inventory
// row, a save, or a text buffer owned by the game.
namespace nicknames {
struct Name {
    char text[128]{};
    bool operator==(const Name& b)const{return std::strcmp(text,b.text)==0;}
};
constexpr uint32_t label(const char* prefix,unsigned index){
    uint32_t h=0;
    auto add=[&](unsigned ch){h+=ch;h+=h<<10;h^=h>>6;};
    while(*prefix)add(*prefix++);
    if(index>=10)add('0'+index/10);
    add('0'+index%10);
    h+=h<<3;h^=h>>11;
    return h+(h<<15);
}
// Both columns can use either group. Only query the actual name labels.
struct Dictionary {
    static constexpr unsigned size=56+63;
    uint32_t key[size]{};
    constexpr Dictionary(){
        for(unsigned i=0;i<size;i++)
            key[i]=i<56?label("veh_name_",i+1):label("veh_last_name_",i-55);
    }
};
inline constexpr Dictionary words{};

// An invalid UTF-8 sequence puts Cairo into a permanent error state for
// the page. Reject the whole name before painting even its first glyph.
inline bool printable(const char* s,unsigned n){
    if(!n||n>=64||s[n])return false;
    for(unsigned i=0;i<n;){
        const unsigned c=static_cast<unsigned char>(s[i++]);
        if(c<32||c==127||c=='~')return false;
        if(c<128)continue;
        if(c<194||c>244)return false;
        unsigned more=c<224?1:c<240?2:3;
        if(i+more>n)return false;
        const unsigned next=static_cast<unsigned char>(s[i]);
        if((c==224&&next<160)||(c==237&&next>=160)||
           (c==240&&next<144)||(c==244&&next>=144))return false;
        while(more--)if((s[i++]&0xc0)!=0x80)return false;
    }
    return true;
}
struct Cache {
    struct Entry {char text[64]{};unsigned attempts=0;bool pending=false;};
    Entry entries[Dictionary::size]{};
    unsigned pending=0;
    const char* get(uint32_t hash){
        if(!hash)return "";
        for(unsigned i=0;i<Dictionary::size;i++){
            if(words.key[i]!=hash)continue;
            auto& e=entries[i];
            if(e.text[0])return e.text;
            if(!e.pending&&e.attempts<3){e.pending=true;++pending;}
            break;
        }
        return nullptr;
    }
    Name read(uint32_t a,uint32_t b){
        Name result;
        if(!a&&!b)return result;
        const auto* first=get(a);
        const auto* second=get(b);
        if(first&&second)std::snprintf(result.text,sizeof result.text,"%s%s%s",first,a&&b?" ":"",second);
        return result;
    }
    // Resolve at most a pair per VISE tick. No requests on idle frames.
    template<class Lookup> bool resolve(Lookup lookup){
        unsigned budget=2;
        bool changed=false;
        for(unsigned i=0;pending&&budget&&i<Dictionary::size;i++){
            auto& e=entries[i];
            if(!e.pending)continue;
            e.pending=false;--pending;--budget;++e.attempts;
            char buf[64]{};
            const auto n=lookup(words.key[i],buf,sizeof buf);
            if(n<sizeof buf&&printable(buf,unsigned(n))){
                std::memcpy(e.text,buf,size_t(n)+1);
                changed=true;
            }
        }
        return changed;
    }
};
}
