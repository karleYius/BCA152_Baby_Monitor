#include "../main/AudioSamples.hpp"
#include "../main/AppML.hpp"
#include "../main/WebJson.hpp"
#include <cassert>
#include <cstring>
#include <limits>
#include <cstdlib>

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
    s.observe(.9,0,0);
    s.observe(.5,1,0);
    s.observe(.8,2,0);
    assert(!s.crying);
    s.observe(.8,3,1705000000);
    assert(s.crying && s.total==11 && s.session==1 && s.alerts==1);
    assert(s.history[0].epoch==1705000000);
    app::events::Report r;
    assert(r.needsStatus(s,true,3) && r.takeAlert(s,true,3));
    r.synced=true; r.previous=true;
    assert(!r.needsStatus(s,true,3) && !r.takeAlert(s,true,3));
    assert(!r.needsStatus(s,false,3) && r.needsStatus(s,true,3));
    for(int t=4;t<10;t++) s.observe(.95,t,0);
    assert(s.total==11);
    s.observe(.4,10,0); s.observe(.4,11,0);
    assert(s.crying);
    s.observe(.4,12,0);
    assert(!s.crying && s.history[0].duration==9);
    s.observe(.9,13,0); s.observe(.9,14,0);
    assert(s.crying && s.total==12 && s.alerts==1);
    s.observe(-1,15,0);
    assert(!s.valid && s.history[0].duration==-2);
    s.observe(.9,122,0); s.observe(.9,123,0);
    assert(s.alerts==2 && !r.takeAlert(s,false,123) && !r.takeAlert(s,true,124));
    assert(!s.fresh(128));
    s.observe(NAN,129,0);
    assert(!s.valid);
    s.observe(1.1,130,0);
    assert(!s.valid);
    s.observe(.9,131,0); s.observe(.9,138,0);
    assert(!s.crying);
    s.observe(.2,137,0);
    assert(!s.valid);
}

static void history() {
    State s;
    for (int t=0;t<150;t++) s.observe(t%5<2?.9f:.1f,t,1705000000+t);
    assert(s.total==30 && s.count==16 && s.history[0].at==146 && s.history[15].at==71);
    char buf[2304];
    assert(app::web::encode(buf,5,s,150,false,true)<0);
    assert(app::web::encode(buf,sizeof buf,s,150,false,true)>0);
    assert(strstr(buf,"\"total\":30") && strstr(buf,"\"at\":71"));
    assert(app::web::encode(buf,sizeof buf,s,150,true,false)>0 && !strstr(buf,"\"at\":71"));
}

int main(int argc, char** argv) {
    if (argc==1) {
        samples(); transitions(); history();
        puts("PASS audio + inference preparation, transitions + cloud policy, history + JSON");
        return 0;
    }
    State s;
    int seconds=atoi(argv[1]), quiet=atoi(argv[2]), cry=atoi(argv[3]);
    for(int t=0;t<=seconds;++t) {
        // Host-only mock. Scripted class scores never derive from volume.
        bool active = t%(quiet+cry)>=quiet;
        int32_t pair[]{int32_t(1000000*sin(t)),0};
        int16_t pcm;
        assert(app::audio::unpack(pair,1,&pcm,1));
        s.observe(active?.94f:.07f,t,1705000000+t);
    }
    char buf[2304];
    assert(app::web::encode(buf,sizeof buf,s,seconds,false,argc==5,true)>0);
    puts(buf);
}
