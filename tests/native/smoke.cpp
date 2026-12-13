#include "AppML.hpp"
#include "../../main/AudioSamples.hpp"
#include "../../main/AppEvents.hpp"
#include <cstdio>
#include <cmath>
#include <cassert>
int main() {
    int16_t window[app::AppML::samples]{};
    assert(app::AppML::classify(nullptr, app::AppML::samples)<0);
    assert(app::AppML::classify(window, 12)<0);
    app::events::State state, guarded;
    int32_t words[2*app::AppML::samples]{};
    for (int pass=0;pass<3;++pass) {
        for(size_t i=0;i<app::AppML::samples;++i)
            words[2*i]=static_cast<int16_t>(9000*sin(i*pass*0.2))*65536;
        assert(app::audio::unpack(words,app::AppML::samples,window,app::AppML::samples));
        float score=app::AppML::classify(window,app::AppML::samples);
        printf("Real model, synthetic input %d, crying=%.6f\n",pass,score);
        assert(score>=0 && score<=1);
        state.observe(score,pass,0);
        guarded.observe(app::audio::usable(window,app::AppML::samples)?score:-1,pass,0);
        assert(!state.crying);
    }
    state.observe(app::AppML::classify(window,app::AppML::samples),3,0);
    printf("Repeated synthetic tone confirmed by detector: %s\n",state.crying?"yes":"no");
    guarded.observe(app::audio::usable(window,app::AppML::samples)?state.score:-1,3,0);
    assert(!guarded.valid && !guarded.crying && guarded.total==0);
    for(size_t i=0;i<app::AppML::samples;++i) window[i]+=static_cast<int16_t>(2000*sin(.057*i));
    assert(app::audio::usable(window,app::AppML::samples));
    float mixed = app::AppML::classify(window,app::AppML::samples);
    guarded.observe(mixed,4,0);
    assert(guarded.valid);
    printf("PASS pure-tone guard, mixed input crying=%.6f\n",mixed);
}
