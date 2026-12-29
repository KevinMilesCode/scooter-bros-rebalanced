#pragma once
// Never let a selection or a pending receipt follow a save load. Save
// callbacks run off the script thread. Do not read blobs or store slot IDs.
namespace session {
std::atomic<uint64_t> epoch{};
uint64_t applied=0,handle=0;
// The host also reads Player and slot metadata in free roam. Only a
// successful SARCnnnn read naming Save Game Data loads a story. The host
// calls finish before returning that data to the game.
void finish(uintptr_t,pengvin_utf8_t container,const pengvin_save_blobs_t* blobs){
    if(!container.data||container.len!=8||std::memcmp(container.data,"SARC",4))return;
    for(unsigned i=4;i<8;++i)if(container.data[i]<'0'||container.data[i]>'9')return;
    if(!blobs||!blobs->title_touches||
       blobs->title_touches(blobs->ctx,PENGVIN_UTF8_LIT("Save Game Data")))++epoch;
}
void install(){
    if(!api->saves.watch||!api->saves.unwatch)return;
    const pengvin_save_watcher_t watcher{sizeof(watcher),nullptr,finish,nullptr,nullptr};
    handle=api->saves.watch(api->saves.ctx,&watcher,0);
}
void stop(){
    if(handle)api->saves.unwatch(api->saves.ctx,handle);
    handle=0;
}
bool stale(){return applied!=epoch.load();}
}
