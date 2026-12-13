#include "../../main/AppML.cpp"
#include "../../main/AppEvents.hpp"
int main() {
    int16_t input[app::AppML::samples]{};
    input[15999]=-16384;
    assert(app::AppML::classify(input,app::AppML::samples)==.91f);
    for(fault=1;fault<=6;++fault) {
        app::events::State s;
        s.observe(.91,0,0);
        float score=app::AppML::classify(input,app::AppML::samples);
        assert(score<0);
        s.observe(score,1,0);
        s.observe(.91,2,0);
        assert(!s.session && !s.crying);
    }
    puts("PASS classifier error, missing or changed labels and invalid scores");
}
