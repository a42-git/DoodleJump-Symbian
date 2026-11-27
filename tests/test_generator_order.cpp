#include "engine.h"
#include <cassert>
#include <cstdio>
int main(){
    assert(sceneDataReady);
    Engine e;e.reset(42);e.frontier=4000LL*Engine::F;e.camera=3500LL*Engine::F;e.flight=Engine::Jet;
    DotNetRandom expected=e.randomState;unsigned next=expected.next();
    assert(!e.wantPredefinedScene());assert(e.rng==next);
    assert(e.randomState.next()==expected.next());
    e.camera=0;expected=e.randomState;assert(!e.wantPredefinedScene());assert(e.randomState.next()==expected.next());
    e.flight=0;e.camera=3500LL*Engine::F;expected=e.randomState;next=expected.next();assert(e.wantPredefinedScene()==(next%20==10));assert(e.rng==next);
    puts("PASS: scenario RNG drawn before flight eligibility, no draw outside generation horizon, normal selection unchanged.");
}
