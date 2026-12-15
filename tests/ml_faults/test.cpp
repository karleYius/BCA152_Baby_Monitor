#include "../../main/AppML.cpp"
#include "../../main/AppEvents.hpp"
int main() {
    int16_t input[app::AppML::samples]{};
    input[15999]=-16384;
    float noise;
    assert(app::AppML::classify(input,app::AppML::samples,&noise)==.91f);
    assert(noise==.09f);
    for(fault=1;fault<=6;++fault) {
        app::events::State s;
        s.observe(.91,0);
        noise=.09f;
        float score=app::AppML::classify(input,app::AppML::samples,&noise);
        assert(score<0 && noise<0);
        s.observe(score,1);
        s.observe(.91,2);
        assert(!s.session && !s.crying);
    }
    puts("PASS classifier error, missing or changed labels and invalid scores");
}
