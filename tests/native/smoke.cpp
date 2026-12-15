#include "AppML.hpp"
#include "../../main/AudioSamples.hpp"
#include "../../main/AppEvents.hpp"
#include <cstdio>
#include <cmath>
#include <cassert>
#include <chrono>
#include <algorithm>
#include <random>

int main(int argc, char** argv) {
    int16_t window[app::AppML::samples]{};
    if (argc == 2) {
        auto file = std::fopen(argv[1], "rb");
        assert(file);
        app::events::State detector;
        int second = 0;
        while (std::fread(window, sizeof window, 1, file) == 1) {
            float p = app::audio::usable(window, app::audio::rate)
                ? app::AppML::classify(window, app::audio::rate) : -1;
            detector.observe(p, second);
            printf("%ds score=%.6f valid=%d crying=%d\n", second++, p, detector.valid, detector.crying);
        }
        assert(!std::ferror(file) && second);
        std::fclose(file);
        return 0;
    }
    assert(app::AppML::classify(nullptr, app::AppML::samples)<0);
    assert(app::AppML::classify(window, 12)<0);
    app::events::State state, guarded;
    int32_t words[2*app::AppML::samples]{};
    for (int pass=0;pass<3;++pass) {
        for(size_t i=0;i<app::AppML::samples;++i)
            words[2*i]=static_cast<int16_t>(9000*sin(i*pass*0.2))*65536;
        assert(app::audio::unpack(words,app::AppML::samples,window,app::AppML::samples));
        float background;
        float score=app::AppML::classify(window,app::AppML::samples,&background);
        assert(background>=0 && background<=1 && std::abs(score+background-1.f)<=.02f);
        printf("Real model, synthetic input %d, crying=%.2f%% | noise=%.2f%%\n",pass,score*100.,background*100.);
        assert(score>=0 && score<=1);
        state.observe(score,pass);
        guarded.observe(app::audio::usable(window,app::AppML::samples)?score:-1,pass);
        assert(!state.crying);
    }
    state.observe(app::AppML::classify(window,app::AppML::samples),3);
    printf("Repeated synthetic tone confirmed by detector: %s\n",state.crying?"yes":"no");
    guarded.observe(app::audio::usable(window,app::AppML::samples)?state.score:-1,3);
    assert(!guarded.valid && !guarded.crying && guarded.total==0);
    for(size_t i=0;i<app::AppML::samples;++i) window[i]+=static_cast<int16_t>(2000*sin(.057*i));
    assert(app::audio::usable(window,app::AppML::samples));
    float mixed = app::AppML::classify(window,app::AppML::samples);
    guarded.observe(mixed,4);
    assert(guarded.valid);
    printf("PASS pure-tone guard, mixed input crying=%.6f\n",mixed);
    guarded.observe(mixed,5);
    printf("Repeated mixed tone false positive=%d\n",guarded.crying);
    using Clock = std::chrono::steady_clock;
    double ms[31];
    for (double& elapsed : ms) {
        auto start = Clock::now();
        float score = app::AppML::classify(window,app::audio::rate);
        elapsed = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        assert(score==mixed);
    }
    std::sort(ms,ms+31);
    printf("Host classify median=%.3f ms p95=%.3f ms\n",ms[15],ms[29]);
    std::mt19937 rng(1191901);
    app::events::State noise;
    for (int second=0;second<10;++second) {
        for (auto& v : window) v = int(rng()%6001)-3000;
        assert(app::audio::usable(window,app::audio::rate));
        float p=app::AppML::classify(window,app::audio::rate);
        assert(p>=0 && p<=1);
        noise.observe(p,second);
        printf("Noise %d crying=%.6f\n",second,p);
    }
    printf("Noise false episodes=%u\n",unsigned(noise.session));
}
