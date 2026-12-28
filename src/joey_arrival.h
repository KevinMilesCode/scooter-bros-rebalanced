#pragma once
#include <cmath>

namespace joey {
// 1.0.2.1 can reuse the original pickup without a player switch. It is
// placed beneath the caller briefly, then moved to a nearby parking spot.
// This signal never substitutes for vehicle identity or saved damage.
struct Point {
    float x=0,y=0,z=0;
    bool valid()const{
        return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z)&&
          std::abs(x)<20000&&std::abs(y)<20000&&std::abs(z)<2000&&(x||y||z);
    }
    float distance2(Point p)const{
        return (x-p.x)*(x-p.x)+(y-p.y)*(y-p.y);
    }
};
struct Arrival {
    Point origin{},caller{},parked{};
    double staged=0,settle=0;
    bool tracking=false;
    void begin(Point source,Point target){
        *this={};
        if(!source.valid()||!target.valid()||source.distance2(target)<40*40)return;
        origin=source;caller=target;tracking=true;
    }
    bool sample(double now,Point v,Point p){
        if(!tracking)return false;
        if(!v.valid()||!p.valid()||p.distance2(caller)>20*20||
            std::abs(p.z-caller.z)>8||(staged&&now-staged>4)){
            tracking=false;return false;
        }
        if(!staged){
            if(v.distance2(p)<=1&&std::abs(p.z-v.z-25.f)<=1)staged=now;
            return false;
        }
        if(v.distance2(origin)<15*15||v.distance2(p)>105*105||std::abs(p.z-v.z)>10){
            settle=0;return false;
        }
        if(!settle||parked.distance2(v)>1||std::abs(v.z-parked.z)>1){
            parked=v;settle=now;return false;
        }
        if(now-settle<.18)return false;
        tracking=false;return true;
    }
};
}
