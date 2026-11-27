#ifndef PCMIXER_H
#define PCMIXER_H
#include <stdint.h>
#include <string.h>
// Non-owning immutable PCM banks. Caller serializes access.
struct PcmMixer {
 enum { Voices=16, Banks=31 };
 struct Bank {const unsigned char *data; int frames;};
 struct Voice {int id,pos; bool loop; unsigned serial;};
 Bank banks[Banks]; Voice voices[Voices]; unsigned serial, steals;
 PcmMixer():serial(0),steals(0){memset(banks,0,sizeof(banks));clear();}
 void clear(){memset(voices,0,sizeof(voices));}
 void bank(int id,const unsigned char *p,int n){if(id>=4&&id<Banks){banks[id].data=p;banks[id].frames=n;}}
 void stop(int id){for(int i=0;i<Voices;++i)if(voices[i].id==id)voices[i].id=0;}
 void play(int id,bool loop=false,int offset=0){if(id<4||id>=Banks||!banks[id].frames||offset<0||offset>=banks[id].frames)return;int slot=-1;for(int i=0;i<Voices;++i){if(loop&&voices[i].id==id)return;if(!voices[i].id&&slot<0)slot=i;}if(slot<0){for(int i=0;i<Voices;++i)if(!voices[i].loop&&(slot<0||voices[i].serial<voices[slot].serial))slot=i;if(slot<0)return;++steals;}Voice &v=voices[slot];v.id=id;v.pos=offset;v.loop=loop;v.serial=++serial;}
 void render(unsigned char *dst,int bytes,int channels,int stride){memset(dst,0,bytes);int n=bytes/(2*channels);for(int f=0;f<n;++f){int sum=0;for(int i=0;i<Voices;++i){Voice &v=voices[i];if(!v.id)continue;const Bank &b=banks[v.id];const unsigned char *p=b.data+2*v.pos;int s=p[0]+256*p[1];sum+=s>=32768?s-65536:s;v.pos+=stride;if(v.pos>=b.frames){if(v.loop)v.pos%=b.frames;else v.id=0;}}if(sum>32767)sum=32767;if(sum< -32768)sum=-32768;unsigned u=unsigned(sum)&65535;for(int c=0;c<channels;++c){*dst++=u&255;*dst++=u>>8;}}}
};
#endif
