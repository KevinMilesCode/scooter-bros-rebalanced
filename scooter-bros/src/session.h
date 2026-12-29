#pragma once
#include "titles.h"
namespace session {
std::atomic<uint64_t> epoch{};
uint64_t applied=0,handle=0;
bool stale(){return applied!=epoch.load();}
std::mutex ledgerLock;
titles::Ledger saved{};
bool readable=false;
std::atomic<bool> saveError{};
// Internal key predates the Carma name. Keep existing development saves readable.
inline pengvin_utf8_t receiptName(){return PENGVIN_UTF8_LIT("suncoast-titles-v1");}
bool story(pengvin_utf8_t name,const pengvin_save_blobs_t* b){
    if(!name.data||name.len!=8||std::memcmp(name.data,"SARC",4))return false;
    for(unsigned i=4;i<8;++i)if(name.data[i]<'0'||name.data[i]>'9')return false;
    return !b||!b->title_touches||b->title_touches(b->ctx,PENGVIN_UTF8_LIT("Save Game Data"));
}
void finish(uintptr_t,pengvin_utf8_t name,const pengvin_save_blobs_t* b){
    if(!story(name,b))return;
    titles::Ledger next{};
    auto n=b&&b->read?b->read(b->ctx,receiptName(),reinterpret_cast<uint8_t*>(&next),sizeof next):PENGVIN_SAVE_FAILED;
    bool ok=n==PENGVIN_SAVE_ABSENT||next.decode(n);
    std::lock_guard<std::mutex> guard(ledgerLock);
    readable=ok;saveError=false;
    saved=ok&&n>=0?next:titles::Ledger{};
    ++epoch;
}
// A successful stage and an accepted title submission restore write access.
// The asynchronous save can still fail after the host accepts it.
struct SaveAttempt {
    uint64_t epoch=UINT64_MAX;
    uint64_t sequence=0;
    bool staged=false;
};
uint64_t saveSequence=0;
thread_local SaveAttempt attempt;
void writeResult(bool failed){
    std::lock_guard<std::mutex> guard(ledgerLock);
    if(attempt.epoch==epoch.load()&&attempt.sequence==saveSequence)saveError=failed;
}
void finishWrite(uintptr_t,pengvin_utf8_t,bool accepted){
    if(attempt.epoch!=UINT64_MAX)writeResult(!attempt.staged||!accepted);
    attempt={};
}
void persist(uintptr_t,pengvin_utf8_t name,const pengvin_save_blobs_t* b){
    attempt={};
    if(!b||!b->title_touches||!story(name,b))return;
    titles::Ledger copy;
    {
        std::lock_guard<std::mutex> guard(ledgerLock);
        if(!readable)return;
        attempt={epoch.load(),++saveSequence,false};copy=saved;
    }
    // An older save can overwrite a newer slot. Clear its mod data even
    // when this save has never had a Carma car. Keep spend after buyback.
    if(!copy.count&&!copy.history.spend&&b->erase){
        attempt.staged=(b->read&&b->read(b->ctx,receiptName(),nullptr,0)==PENGVIN_SAVE_ABSENT)||
            b->erase(b->ctx,receiptName());
    }else if(b->write){
        attempt.staged=b->write(b->ctx,receiptName(),reinterpret_cast<const uint8_t*>(&copy),sizeof copy);
    }
    if(!attempt.staged)writeResult(true);
}
bool snapshot(titles::Ledger& out){
    std::lock_guard<std::mutex> guard(ledgerLock);
    if(!readable||stale()||saveError||!handle)return false;
    out=saved;return true;
}
bool change(const titles::Record& r,bool add,uint64_t expected){
    std::lock_guard<std::mutex> guard(ledgerLock);
    // New transactions require snapshot(). Reconcile a game operation that
    // already finished even when its titles must wait for the next save.
    if(!readable||stale()||epoch.load()!=expected||!handle)return false;
    return add?saved.accept(r):saved.erase(r);
}
void install(){
    if(!api->saves.watch||!api->saves.unwatch)return;
    const pengvin_save_watcher_t watcher{sizeof(watcher),nullptr,finish,persist,finishWrite};
    handle=api->saves.watch(api->saves.ctx,&watcher,0);
}
void stop(){
    if(handle)api->saves.unwatch(api->saves.ctx,handle);
    handle=0;
}
}
