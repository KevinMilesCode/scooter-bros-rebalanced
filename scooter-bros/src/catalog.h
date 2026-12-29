#pragma once
struct ModelSpec { U model; uint32_t spec; const char* title; int estimate=0; };
constexpr ModelSpec models[]={
#include "catalog.inc"
};
const ModelSpec* catalog(U model){
    const auto* end=models+sizeof(models)/sizeof(*models);
    auto it=std::lower_bound(models,end,model,[](const ModelSpec& m,U key){return m.model<key;});
    return it!=end&&it->model==model?it:nullptr;
}
constexpr bool ordered(){
    for(size_t i=1;i<sizeof(models)/sizeof(*models);++i)
        if(models[i-1].model>=models[i].model)return false;
    return true;
}
static_assert(ordered(),"Unique sorted model hashes required");
