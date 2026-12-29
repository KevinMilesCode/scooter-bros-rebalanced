// ScooterBros list and service focus, Xbox build 1794606036. The app copies the
// highlighted record on focus, before the separate "request vehicle" screen.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace scooter {
// The owner of the highlighted registration is +d4. +11c is the
// character holding the phone and can differ on a shared vehicle list.
inline constexpr char designation(uint32_t character){
    return character==0x072b3ff4u?'J':character==0xd058819fu?'L':0;
}
// The stock list groups My Vehicles (0) and Garage (2). The category
// is independent of whether the game will take the selected request.
inline constexpr bool deliverySection(uint32_t section){
    return section==0||section==2;
}
inline constexpr bool requestAllowed(uint32_t section,uint32_t reason,uint32_t serviceReason){
    return deliverySection(section)&&!reason&&!serviceReason;
}
struct Arena {
    uintptr_t base, size;
    bool valid() const {
        return base && !(base & 7) && size >= 4096 && size <= 64 * 1024 * 1024 && base <= UINTPTR_MAX - size;
    }
    bool contains(uintptr_t p, size_t n) const { return !(p & 7) && p >= base && n <= size && p - base <= size - n; }
};

struct Identity {
    uint64_t model = 0;
    uint32_t serial = 0, variant = 0, saveKey = 0;
    bool valid() const { return model && serial && serial != UINT32_MAX && saveKey && saveKey != UINT32_MAX; }
};
class Focus {
    Identity current{};
    bool service = false;
    static constexpr uint32_t appId = 0xbb08193c, phoneId = 0xc44a10d7, listId = 0xb05c3242, serviceId = 0x3d4d7e7b;
    struct Header {
        uint64_t type;
        uint32_t flags, tag;
        bool active(uint32_t id) const { return (flags & 255) == 1 && tag == id; }
    };
    struct Screen {
        Header header;
        uint32_t page;
    };
    struct App {
        Header header;
        uint8_t pad0[0xc0 - sizeof(Header)];
        uintptr_t list;
        uint8_t pad1[8];
        uint32_t record;
        uint8_t pad2[0xe8 - 0xd4];
        uint64_t model;
        uint8_t pad3[0x100 - 0xf0];
        uint32_t variant, saveKey;
        uint8_t pad3b[0x114 - 0x108];
        uint32_t area, row;
        uint8_t pad4[0x180 - 0x11c];
        uintptr_t phone, screen;
    };
    static_assert(offsetof(App, variant) == 0x100 && offsetof(App, saveKey) == 0x104 && offsetof(App, record) == 0xd0 &&
                  offsetof(App, model) == 0xe8 && offsetof(App, area) == 0x114 && offsetof(App, screen) == 0x188 &&
                  sizeof(App) == 0x190 && offsetof(Screen, page) == 0x10);
    // Compare only small scalar candidates in the already validated phone app.
    // A changing field is not proof of membership or a basis for a charge.
    uint32_t candidate[96]{};
    uint32_t activePage=0,options=0;
    uint64_t appType=0,screenType=0;
    Arena arena{};
    uintptr_t owner = 0, offset = 0;
    double next = 0;
    bool wasUp = false;
    uint32_t chunk[32768]{}; // single reusable 128 KiB buffer, kept off the script stack

    // phone_app_vehicle_management_main and ..._service share the selected car.
    // The actions on the service page are not vehicle rows. Read the record again
    // even there; never pin a previous texture after the screen or phone closes.
    template <class Read> bool inspect(Read read, uintptr_t p, uint64_t& key) {
        App a;
        Header phone;
        Screen screen;
        if (!arena.contains(p, sizeof(a)) || !read(p, &a, sizeof(a)) || !a.header.active(appId) ||
            !arena.contains(a.phone, sizeof(phone)) || !read(a.phone, &phone, sizeof(phone)) ||
            !phone.active(phoneId) || !arena.contains(a.screen, sizeof(screen)) ||
            !read(a.screen, &screen, sizeof(screen)) || !screen.header.active(appId))
            return false;
        activePage=screen.page;appType=a.header.type;screenType=screen.header.type;
        std::memcpy(candidate,&a,sizeof candidate);
        if(screen.page!=listId&&screen.page!=serviceId)return true;
        if (screen.page == listId) {
            uint32_t count = 0;
            options=0;
            if (a.area > 2 || !arena.contains(a.list, 0x14) || !read(a.list + 0x10, &count, sizeof(count)) ||
                count > 1024)
                return true;
            options=count;
            if(a.row>=count)return true;
        }
        if(!a.record||a.record==UINT32_MAX||!a.model||a.model==UINT64_MAX)return true;
        service = screen.page == serviceId;
        key = a.model;
        current = {key, a.record, a.variant, a.saveKey};
        return true;
    }

  public:
    bool listPage()const{return activePage==listId;}
    bool servicePage()const{return activePage==serviceId;}
    // Decode the managed list only after locating the exact currently
    // highlighted record (serial, model, item and save key together).
    // Accept a contiguous value array or an array of row references.
    template<class Read>bool models(Read read,uint64_t* models,unsigned n)const{
        if(!listPage()||!current.valid()||!n||n!=options||n>512||candidate[0x118/4]>=n)return false;
        const unsigned pos=candidate[0x118/4];
        uintptr_t list=0,buf=0;
        std::memcpy(&list,candidate+0xc0/4,8);
        struct HeaderArray {uintptr_t type;uint32_t len,capacity,stride;};
        HeaderArray h{};
        if(!arena.contains(list,24)||!read(list+8,&buf,8)||!arena.contains(buf,40)||
           !read(buf,&h,sizeof h)||h.len<n||h.len>h.capacity||h.capacity>4096||
           (h.stride!=8&&(h.stride<56||h.stride>256||h.stride%4))||
           !arena.contains(buf+40,n*h.stride))return false;
        auto inspectRow=[&](unsigned i,uint32_t* words,unsigned size){
            uintptr_t address=buf+40+i*h.stride;
            if(h.stride==8){
                if(!read(address,&address,8)||!arena.contains(address,size))return false;
            }else if(size>h.stride)return false;
            return read(address,words,size);
        };
        uint32_t words[64]{};
        const unsigned size=h.stride==8?128:h.stride;
        if(!inspectRow(pos,words,size))return false;
        unsigned index=64;
        for(unsigned j=0;j+14<=size/4;j++){
            uint64_t model=0;std::memcpy(&model,words+j+6,8);
            if(words[j]==current.serial&&model==current.model&&words[j+12]==current.variant&&words[j+13]==current.saveKey){
                if(index!=64)return false;
                index=j;
            }
        }
        if(index==64)return false;
        for(unsigned i=0;i<n;i++){
            if(!inspectRow(i,words,(index+14)*4))return false;
            uint64_t model=0;std::memcpy(&model,words+index+6,8);
            if(!model||model==UINT64_MAX||!words[index]||words[index]==UINT32_MAX)return false;
            models[i]=model;
        }
        return models[pos]==current.model;
    }
    // Capture the two service flags together at script boundaries. Require
    // the same active app, phone, record and fee table as the last sample.
    template<class Read> bool serviceBits(Read read,unsigned& bits)const{
        if(!bound()||!current.valid()||!arena.contains(owner,sizeof(App)))return false;
        App a{};
        if(!read(owner,&a,sizeof a)||!a.header.active(appId)||a.header.type!=appType||
           a.record!=current.serial||a.model!=current.model||a.saveKey!=current.saveKey||
           !arena.contains(a.phone,sizeof(Header)))return false;
        uint32_t v[96];
        std::memcpy(v,&a,sizeof v);
        if(v[0x15c/4]!=100||v[0x168/4]!=12500||v[0x144/4]>1||v[0x14c/4]>1)return false;
        bits=v[0x144/4]|(v[0x14c/4]<<1);
        return true;
    }
    // The app contains an embedded copy of the highlighted row. Only this
    // temporary copy can be repriced. Never follow its list into inventory.
    struct Checkout {
        uintptr_t address=0;
        uint32_t page=0,words[96]{};
        Identity id{};
        uint32_t at(unsigned offset)const{return words[offset/4];}
        bool service()const{return page==serviceId;}
        bool available()const{return requestAllowed(at(0x114),at(0x130),service()?at(0x158):0);}
        bool consistent()const{
            return at(0xfc)==at(0x120)&&(!service()||at(0x150)==at(0x120));
        }
    };
    template<class Read>bool checkout(Read read,Checkout& dst)const{
        if(!current.valid()||!owner||!arena.contains(owner,sizeof(App)))return false;
        App a{};
        Header phone{};
        Screen view{};
        auto type=[&](uint64_t p,uint32_t key,uint16_t bytes){
            uint32_t k=0;uint16_t b=0;
            return p>=65536&&p<0x7fffffffff00ull&&!(p&7)&&
                read(p+0x18,&k,4)&&k==key&&read(p+0x70,&b,2)&&b==bytes;
        };
        if(!read(owner,&a,sizeof a)||!a.header.active(appId)||a.header.type!=appType||
           !type(a.header.type,0xfad8c5f9,464)||!arena.contains(a.phone,sizeof phone)||
           !read(a.phone,&phone,sizeof phone)||!phone.active(phoneId)||
           !arena.contains(a.screen,sizeof view)||!read(a.screen,&view,sizeof view)||
           !view.header.active(appId)||!type(view.header.type,0x63bcde79,184)||
           (view.page!=listId&&view.page!=serviceId)||a.model!=current.model||
           a.record!=current.serial||a.variant!=current.variant||a.saveKey!=current.saveKey||
           a.area>2||a.row>=1024)return false;
        std::memcpy(dst.words,&a,sizeof dst.words);
        dst.id=current;dst.page=view.page;dst.address=owner;
        return dst.at(0x15c)==100&&dst.at(0x160)==125&&dst.at(0x164)==450&&
            dst.at(0x168)==12500&&dst.at(0x16c)==100&&dst.at(0x128)<=1000000&&
            dst.at(0x144)<=1&&dst.at(0x14c)<=1;
    }
    uint32_t fieldOffset(uintptr_t address)const{
        if(!activePage||!owner||address<owner||address-owner>=sizeof candidate)return 0;
        return uint32_t(address-owner);
    }
    uint64_t appClass()const{return onService()?appType:0;}
    uint64_t serviceClass()const{return onService()?screenType:0;}
    uint32_t count() const{return activePage==listId?options:0;}
    uint32_t page() const { return activePage; }
    uint32_t field(unsigned i) const { return activePage&&i<96?candidate[i]:UINT32_MAX; }
    // The two word lists are a separate screen nested inside Rename.
    // Neither page exposes a selectable car or authorizes a Request.
    bool editingName(const Identity& id,uintptr_t app)const{
        if(!app||owner!=app||!id.valid()||
           (activePage!=0xe73ebaec&&activePage!=0x9004aaed))return false;
        const uint64_t model=field(0xe8/4)|(uint64_t(field(0xec/4))<<32);
        return field(0xd0/4)==id.serial&&model==id.model&&
            field(0x100/4)==id.variant&&field(0x104/4)==id.saveKey;
    }
    bool onService() const { return current.valid() && service; }
    Identity identity() const { return current; }
    void reset() {
        current = {};
        activePage=0;
        arena = {};
        owner = offset = 0;
        next = 0;
        wasUp = false;
    }
    bool bound() const { return owner != 0; }
    template <class Read> uint64_t poll(Arena live, Read read, double now, bool phoneUp) {
        current = {};
        activePage=0;
        if (!live.valid()) {
            reset();
            return 0;
        }
        if (live.base != arena.base || live.size != arena.size) {
            reset();
            arena = live;
        }
        uint64_t key = 0;
        if (owner) {
            if (inspect(read, owner, key))
                return key;
            owner = 0;
            offset = 0;
            next = 0;
        }
        // The ped task is only a wake-up hint: it need not stay active in a vehicle.
        if (phoneUp && !wasUp)
            next = 0;
        wasUp = phoneUp;
        if (now < next)
            return 0;
        int candidates = 0;
        for (int n = 0; n < (phoneUp ? 8 : 4) && offset < arena.size; ++n) {
            const size_t bytes = std::min<size_t>(sizeof(chunk), arena.size - offset);
            const uintptr_t start = arena.base + offset;
            offset += bytes;
            if (!read(start, chunk, bytes))
                continue;
            // Tag at +12 in an 8-aligned object. Its header can straddle two chunks.
            for (size_t i = 1; i < bytes / sizeof(uint32_t); i += 2) {
                if (chunk[i] != appId)
                    continue;
                if (++candidates > 16) { offset -= bytes - i * 4 + 4; return 0; }
                const uintptr_t tag = start + i * 4;
                if (tag >= arena.base + 12 && inspect(read, tag - 12, key)) {
                    owner = tag - 12;
                    return key;
                }
            }
        }
        if (offset >= arena.size) {
            offset = 0;
            next = now + (phoneUp ? .12 : .60);
        } else
            next = now + (phoneUp ? 0 : .05);
        return 0;
    }
};
} // namespace scooter
