#pragma once
#include "pengvin_mod.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

// Script callback wall time and host callback intervals are different measurements.
// Only aggregate counts and times are kept. The host writes log lines asynchronously.
namespace {
struct Perf {
    using Clock=std::chrono::steady_clock;
    enum Work : unsigned { Idle=0, Sample=1, Scan=2, Filter=4, Act=8, Capture=16, Observe=32, Reset=64 };
    struct Window {
        unsigned ticks=0,first=0,last=0,slow=0,over1=0,gaps=0,valid=0,maxCalls=0,peakFrame=0,peakWork=0;
        unsigned activities[7]{},bins[24]{};
        uint64_t calls=0,total=0,peak=0;
        double elapsed=0,interval=0,maxDt=0;
    } w{},total{};
    const pengvin_host_api_t* api=nullptr;
    uint32_t option=0;
    bool enabled=false;
    unsigned activity=0,calls=0;
    Clock::time_point start{};
    bool install(const pengvin_host_api_t* h) {
        api=h;
        option=h->config.register_bool(h->config.ctx,PENGVIN_UTF8_LIT("perf_log"),
            PENGVIN_UTF8_LIT("Performance log"),
            PENGVIN_UTF8_LIT("Write local timing summaries every 10 seconds and at normal shutdown."),
            true,nullptr,0);
        return option!=0;
    }
    void note(const char* line) {
        api->log(api->ctx,PENGVIN_LOG_INFO,{reinterpret_cast<const uint8_t*>(line),std::strlen(line)});
    }
    void begin() {
        activity=calls=0;
        bool next=api->config.get_bool(api->config.ctx,option);
        if (enabled && !next) flush(true);
        enabled=next;
        if (enabled) start=Clock::now();
    }
    void report(const Window& w,const char* reason) {
        if (!w.ticks) return;
        unsigned p95=0,run=0;
        for (unsigned i=0;i<24;++i) {
            run+=w.bins[i];
            if (uint64_t(run)*100>=uint64_t(w.ticks)*95) {p95=1u<<i;break;}
        }
        char tags[80]{};
        const char* names[]={"sample","scan","filter","act","capture","observe","reset"};
        for(unsigned i=0;i<7;++i) if (w.peakWork & (1u<<i)) {
            if (tags[0]) std::strcat(tags,"+");
            std::strcat(tags,names[i]);
        }
        char line[720];
        std::snprintf(line,sizeof line,
            "PerfV1 %s unix_s=%lld frames=%u..%u ticks=%u elapsed_s=%.3f avg_us=%.3f p95_le_us=%u "
            "peak_us=%.3f peak_frame=%u peak_work=%s over_1ms=%u calls=%llu peak_calls=%u "
            "sample_ticks=%u scan_ticks=%u filter_ticks=%u act_ticks=%u capture_ticks=%u observe_ticks=%u reset_ticks=%u "
            "host_avg_ms=%.3f host_max_ms=%.3f host_over_33ms=%u host_gaps_over_250ms=%u",
            reason,static_cast<long long>(std::time(nullptr)),w.first,w.last,w.ticks,w.elapsed,
            double(w.total)/w.ticks/1000.,p95,double(w.peak)/1000.,w.peakFrame,tags[0]?tags:"idle",
            w.over1,static_cast<unsigned long long>(w.calls),w.maxCalls,w.activities[0],w.activities[1],
            w.activities[2],w.activities[3],w.activities[4],w.activities[5],w.activities[6],
            w.valid?w.interval*1000./w.valid:0.,w.maxDt*1000.,w.slow,w.gaps);
        note(line);
    }
    void flush(bool stop) {
        if (w.ticks) {
            if (!total.ticks) total.first=w.first;
            total.last=w.last;total.ticks+=w.ticks;total.elapsed+=w.elapsed;
            total.total+=w.total;total.calls+=w.calls;total.over1+=w.over1;
            total.maxCalls=std::max(total.maxCalls,w.maxCalls);
            total.slow+=w.slow;total.valid+=w.valid;total.gaps+=w.gaps;
            total.interval+=w.interval;total.maxDt=std::max(total.maxDt,w.maxDt);
            if (w.peak>total.peak) {
                total.peak=w.peak;total.peakFrame=w.peakFrame;total.peakWork=w.peakWork;
            }
            for (unsigned i=0;i<24;++i) total.bins[i]+=w.bins[i];
            for (unsigned i=0;i<7;++i) total.activities[i]+=w.activities[i];
            report(w,stop?"shutdown":"periodic");
            w={};
        }
        if (stop) {report(total,"session");total={};}

    }
    void end(uint32_t frame,double dt) {
        if (!enabled) return;
        const auto ns=static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count());
        if (!w.ticks) w.first=frame;
        w.last=frame;++w.ticks;
        w.total+=ns;w.calls+=calls;w.maxCalls=std::max(w.maxCalls,calls);
        if (ns>w.peak) {w.peak=ns;w.peakFrame=frame;w.peakWork=activity;}
        w.over1+=ns>1000000;
        unsigned bin=0;
        while (bin<23 && ns>(uint64_t(1000)<<bin)) ++bin;
        ++w.bins[bin];
        for(unsigned i=0;i<7;++i) if (activity & (1u<<i)) ++w.activities[i];
        if (std::isfinite(dt) && dt>0) {
            w.elapsed+=dt;
            if (dt>0.250) ++w.gaps;
            else {++w.valid;w.interval+=dt;w.maxDt=std::max(w.maxDt,dt);w.slow+=dt>0.033;}
        }
        if (w.elapsed>=10.) flush(false);
    }
} perf;
inline void stopPerf(uintptr_t) noexcept {perf.flush(true);}
}
