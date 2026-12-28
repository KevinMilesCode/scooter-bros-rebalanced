#pragma once
// Confirm class metadata against the selected object before recording names.
// Only field name hashes, offsets and widths leave the reader. No object
// values, scripts, pointers or save contents are copied into the metadata log.
struct Schema {
    struct Field { U name; uint32_t key,offset,type; uint16_t width,flags; };
    static_assert(sizeof(Field)==24);
    bool attempted=false;
    void record(const char* name,U type,unsigned depth=0){
        if(!stockdb::region(type,136)||type>=0x800000000000ull)return;
        struct Info {
            uint8_t unused[24];uint32_t key;uint8_t before[28];
            U fields;uint8_t pad[48];uint16_t bytes;uint8_t gap[4];uint16_t count;
        } meta{};
        static_assert(offsetof(Info,fields)==0x38&&offsetof(Info,count)==0x76);
        if(!readTitle(type,&meta,sizeof meta))return;
        char line[160];
        std::snprintf(line,sizeof line,"TypeV1 %s class=%08x bytes=%u fields=%u",name,meta.key,unsigned(meta.bytes),unsigned(meta.count));
        perf.note(line);
        U parent{};
        if(depth<2&&readTitle(type+0x20,&parent,sizeof parent)&&parent&&parent!=type)
            record("base",parent,depth+1);
        if(!meta.key||meta.key==UINT32_MAX||
            meta.count==0||meta.count>96||meta.bytes<16||meta.bytes>8192||
            !stockdb::region(meta.fields,meta.count*sizeof(Field))||meta.fields>=0x800000000000ull)return;
        Field fields[96]{};
        if(!readTitle(meta.fields,fields,meta.count*sizeof(Field)))return;
        for(unsigned i=0;i<meta.count;i++){
            const auto& f=fields[i];
            if(f.offset>=meta.bytes||f.width>meta.bytes-f.offset)fields[i]={};
        }
        for(unsigned start=0;start<meta.count;start+=12){
            char line[440];
            int n=std::snprintf(line,sizeof line,"ClassV1 %s class=%08x bytes=%u",name,meta.key,unsigned(meta.bytes));
            for(unsigned i=start;i<meta.count&&i<start+12;++i){
                const auto& f=fields[i];
                n+=std::snprintf(line+n,sizeof line-size_t(n)," %03x/%u=%08x",f.offset,unsigned(f.width),f.key);
            }
            perf.note(line);
        }
    }
    void observe(){
        if(attempted||!focus.onService()||!focus.appClass())return;
        attempted=true;
        record("app",focus.appClass());
        record("service",focus.serviceClass());
    }
} schema;
