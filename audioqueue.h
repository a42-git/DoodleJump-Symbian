#ifndef AUDIOQUEUE_H
#define AUDIOQUEUE_H
#include <stdint.h>
struct AudioQueue {
 enum { Capacity=64, MaxAgeMs=45 }; int items[Capacity],head,count; int64_t times[Capacity]; unsigned dropped,expired,epoch; bool active,quit;
 AudioQueue():head(0),count(0),dropped(0),expired(0),epoch(0),active(false),quit(false){}
 void reset(bool a){head=count=0;active=a;++epoch;}
 bool push(int id,int64_t now=0){if(!active||quit)return false;if(count==Capacity){++dropped;return false;}int i=(head+count)%Capacity;items[i]=id;times[i]=now;++count;return true;}
 bool pop(int &id,int64_t now=0){while(count){int i=head;head=(head+1)%Capacity;--count;id=items[i];if(id<0||id==12||id==19||now-times[i]<=MaxAgeMs)return true;++expired;}return false;}
};
#endif
