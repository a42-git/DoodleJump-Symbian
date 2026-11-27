#include "audioqueue.h"
#include <cassert>
#include <cstdio>
int main(){AudioQueue q;int id;assert(!q.push(4));q.reset(true);for(int i=0;i<64;++i)assert(q.push(i));assert(!q.push(99)&&q.dropped==1);for(int i=0;i<32;++i){assert(q.pop(id)&&id==i);assert(q.push(i+64));}for(int i=32;i<96;++i)assert(q.pop(id)&&id==i);assert(!q.pop(id));q.push(4);unsigned e=q.epoch;q.reset(false);assert(q.epoch==e+1&&!q.pop(id)&&!q.push(4));q.reset(true);assert(q.push(-12)&&q.pop(id)&&id==-12);q.push(14,100);q.push(15,120);q.push(-12,100);assert(q.pop(id,150)&&id==15&&q.expired==1);assert(q.pop(id,200)&&id==-12);q.push(4,200);assert(!q.pop(id,246)&&q.expired==2);q.quit=true;assert(!q.push(4));puts("PASS: queue FIFO, wrap, overflow, reset, pause, shutdown and signed stop events.");}
