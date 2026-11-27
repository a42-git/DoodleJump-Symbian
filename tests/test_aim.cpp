#include "engine.h"
#include <cassert>
#include <cstdio>
int main(){Engine e;e.aimMode=1;e.requestFire(500*Engine::F);e.updateShots();assert(e.shotCount==1&&e.shots[0].vx==0);e.reset();e.aimMode=2;e.requestFire(-600*Engine::F);e.requestFire(900*Engine::F);e.updateShots();assert(e.shotCount==2&&e.shots[0].vx==-600*Engine::F&&e.shots[1].vx==900*Engine::F);e.reset();assert(e.aimMode==0);e.requestFire();e.updateShots();assert(e.shotCount==1&&e.shots[0].vx!=0);puts("PASS: automatic, straight-up, touch aim and distinct queued touch positions.");}
