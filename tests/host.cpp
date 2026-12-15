#include "../main/AudioSamples.hpp"
#include "../main/AppML.hpp"
#include "../main/AppEvents.hpp"
#include <cassert>
#include <cstdio>

using app::events::State;

static void samples() {
    assert(!app::audio::pinsValid(-1,5,6) && !app::audio::pinsValid(4,4,6));
    int32_t raw[]{INT32_MIN, 42, INT32_MAX, -1, -65536, 0, 0, 1234};
    int16_t window[app::AppML::samples]{};
    assert(!app::audio::hasVariation(window,app::AppML::samples));
    assert(!app::audio::unpack(raw,4,window,3));
    assert(!app::audio::unpack(nullptr,4,window,4));
    assert(!app::audio::unpack(raw,0,window,4));
    assert(app::audio::unpack(raw,4,window,4));
    assert(app::audio::hasVariation(window,app::AppML::samples));
    assert(window[0]==-32768 && window[1]==32767 && window[2]==-1 && !window[3]);
    float out[4];
    assert(!app::AppML::prepare(window,0,4,out) && out[0]==-1.f && out[1]<1 && out[1]>.99f);
    assert(app::AppML::prepare(nullptr,0,4,out)<0 && app::AppML::prepare(window,app::AppML::samples,1,out)<0);
    assert(app::AppML::prepare(window,SIZE_MAX,1,out)<0);
    assert(!app::AppML::prepare(window,app::AppML::samples-1,1,out));
}

static void transitions() {
    State s;
    s.total=10;
    s.observe(.9,0);
    s.observe(.5,1);
    s.observe(.8,2);
    assert(!s.crying);
    s.observe(.8,3);
    assert(s.crying && s.total==11 && s.session==1 && s.alerts==1);
    app::events::Report r;
    assert(r.needsStatus(s,true,3) && r.takeAlert(s,true,3));
    r.synced=true; r.previous=true;
    assert(!r.needsStatus(s,true,3) && !r.takeAlert(s,true,3));
    assert(!r.needsStatus(s,false,3) && r.needsStatus(s,true,3));
    for(int t=4;t<10;t++) s.observe(.95,t);
    assert(s.total==11);
    s.observe(.4,10); s.observe(.4,11);
    assert(s.crying);
    s.observe(.4,12);
    assert(!s.crying);
    s.observe(.9,13); s.observe(.9,14);
    assert(s.crying && s.total==12 && s.alerts==1);
    s.observe(-1,15);
    assert(!s.valid);
    s.observe(.9,122); s.observe(.9,123);
    assert(s.alerts==2 && !r.takeAlert(s,false,123) && !r.takeAlert(s,true,124));
    assert(!s.fresh(128));
    s.observe(NAN,129);
    assert(!s.valid);
    s.observe(1.1,130);
    assert(!s.valid);
    s.observe(.9,131); s.observe(.9,138);
    assert(!s.crying);
    s.observe(.2,137);
    assert(!s.valid);
}

static void counters() {
    State s;
    for (int t=0;t<150;t++) s.observe(t%5<2?.9f:.1f,t);
    assert(s.total==30 && s.session==30 && s.alerts==2 && !s.crying);
}

int main() {
    samples(); transitions(); counters();
    puts("PASS audio, inference preparation, transitions, episode counters and cloud policy");
}
