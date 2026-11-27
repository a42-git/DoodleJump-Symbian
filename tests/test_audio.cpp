#include "pcmixer.h"
#include "engine.h"
#include <cassert>
#include <cstdio>
static int val(unsigned char *p){int v=p[0]+256*p[1];return v>=32768?v-65536:v;}
static bool has(const Engine &e,int id){for(int i=0;i<e.audioCount;++i)if(e.audioQueue[i]==id)return true;return false;}
int main(){PcmMixer m;unsigned char a[]={0x30,0x75,0xd0,0x8a,1,0,2,0};unsigned char out[32];m.bank(4,a,4);m.bank(12,a,4);m.render(out,8,1,1);assert(!val(out));m.play(4);m.play(4);m.render(out,8,1,1);assert(val(out)==32767&&val(out+2)==-32768&&val(out+4)==2&&val(out+6)==4);m.render(out,2,1,1);assert(!val(out));m.play(12,true);m.play(12,true);m.render(out,12,2,2);assert(val(out)==30000&&val(out+2)==30000&&val(out+4)==1&&val(out+8)==30000);m.stop(12);m.render(out,4,2,1);assert(!val(out));for(int i=0;i<20;++i)m.play(4);assert(m.steals==4);m.clear();m.render(out,8,1,1);assert(!val(out));
Engine e;e.count=0;e.add(160*2048,100*2048,Engine::Green,0);e.frontier=Engine::ViewH;e.y=101*2048;e.vy=-540*2048;e.step(0);assert(has(e,4));e.audioCount=0;e.fire();assert(has(e,14));e.fire();assert(has(e,15));e.audioCount=0;e.count=0;e.y=1;e.vy=-540*2048;e.step(0);assert(has(e,7));e.reset();assert(e.audioCount==0);puts("PASS: mixer silence, overlap, clipping, stereo, rate fallback, looping, stop, voice stealing, reset; bounce, shot, death event IDs.");}
