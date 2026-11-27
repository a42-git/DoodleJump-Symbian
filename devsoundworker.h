#ifndef DEVSOUNDWORKER_H
#define DEVSOUNDWORKER_H
#include <QThread>
#include <QMutex>
#include <QMutexLocker>
#include <QByteArray>
#include <QString>
#include <e32base.h>
#include <mmf/server/sounddevice.h>
#include <mmf/server/mmfdatabuffer.h>
#include "pcmixer.h"
#include "benchmarkclock.h"
#ifndef DOODLE_AUDIO_BYTES
#define DOODLE_AUDIO_BYTES 2048
#endif
// Native object and scheduler live exclusively on the worker thread.
// Shared mutex protects only mixer operations and plain state, never MMF calls.
class DevSoundWorker : public QThread, private MDevSoundObserver {
 QMutex mutex; PcmMixer mixer; QByteArray pcm[31];
 bool active,quit; int limit,streamLimit; unsigned epoch,seenEpoch; int loaded,state,error,configured,requested,actual,channels,stride,rate;
 unsigned callbacks,underruns,restarts,events; qint64 lastCallback,gapSum,gapMax; unsigned gaps;
 CMMFDevSound *device; CPeriodic *timer; BenchmarkClock clock;
 bool initializing,playing; int retries; qint64 retryAt;
 static TInt poll(TAny *p){return static_cast<DevSoundWorker*>(p)->pump();}
 void setState(int s,int e){QMutexLocker g(&mutex);state=s;error=e;}
 void startL(){device=CMMFDevSound::NewL();initializing=true;setState(1,0);device->InitializeL(*this,KMMFFourCCCodePCM16,EMMFStatePlaying);}
 void stopDevice(){initializing=false;playing=false;if(device){device->Stop();delete device;device=0;}}
 void fail(int err){playing=false;initializing=false;setState(4,err);retryAt=clock.nowNs()+500000000LL;}
 TInt pump(){bool a,q;unsigned ep;int cap;{QMutexLocker g(&mutex);a=active;q=quit;ep=epoch;cap=limit;}
   if(q){CActiveScheduler::Stop();return 0;}
   if(ep!=seenEpoch){seenEpoch=ep;stopDevice();{QMutexLocker g(&mutex);if(a){streamLimit=cap;callbacks=underruns=gaps=0;gapSum=gapMax=0;requested=actual=0;}}retries=0;retryAt=0;lastCallback=0;setState(0,0);}
   if(a&&!playing&&!initializing&&retries<4&&clock.nowNs()>=retryAt){stopDevice();lastCallback=0;++retries;{QMutexLocker g(&mutex);++restarts;}TRAPD(e,startL());if(e)fail(e);}
   return 1;
 }
 void configureL(){TMMFCapabilities c=device->Config();TMMFCapabilities caps=device->Capabilities();
   int r=(caps.iRate&EMMFSampleRate44100Hz)?44100:22050;
   if(r==22050&&!(caps.iRate&EMMFSampleRate22050Hz))User::Leave(KErrNotSupported);
   int ch=(caps.iChannels&EMMFMono)?1:2;
   c.iRate=r==44100?EMMFSampleRate44100Hz:EMMFSampleRate22050Hz;c.iChannels=ch==1?EMMFMono:EMMFStereo;c.iEncoding=EMMFSoundEncoding16BitPCM;
   c.iBufferSize=DOODLE_AUDIO_BYTES;TRAPD(e,device->SetConfigL(c));if(e){c.iBufferSize=device->Config().iBufferSize;device->SetConfigL(c);}
   c=device->Config();{QMutexLocker g(&mutex);rate=r;channels=ch;stride=r==44100?1:2;configured=c.iBufferSize;}
   device->SetVolume(device->MaxVolume()/2);playing=true;setState(2,0);device->PlayInitL();
 }
 void InitializeComplete(TInt e){initializing=false;if(e){fail(e);return;}TRAPD(err,configureL());if(err)fail(err);}
 void BufferToBeFilled(CMMFBuffer *buffer){if(!playing||!device||!buffer)return;
   CMMFDataBuffer *b=static_cast<CMMFDataBuffer*>(buffer);TDes8 &data=b->Data();int req=b->RequestSize();int n=req>0?req:data.MaxLength();if(n>data.MaxLength())n=data.MaxLength();
   if(streamLimit>0&&n>streamLimit)n=streamLimit;
   qint64 now=clock.nowNs();{QMutexLocker g(&mutex);n-=n%(channels*2);if(n>0){data.SetLength(n);if(active&&epoch==seenEpoch&&!quit)mixer.render(const_cast<TUint8*>(data.Ptr()),n,channels,stride);else data.FillZ();}requested=req;actual=n;++callbacks;if(lastCallback){qint64 gap=now-lastCallback;gapSum+=gap;if(gap>gapMax)gapMax=gap;++gaps;}lastCallback=now;state=3;}
   if(n<=0){fail(KErrArgument);return;}b->SetLastBuffer(EFalse);device->PlayData();
 }
 void PlayError(TInt e){if(e==KErrUnderflow){QMutexLocker g(&mutex);++underruns;}fail(e);}
 void ToneFinished(TInt){} void BufferToBeEmptied(CMMFBuffer*){} void RecordError(TInt){} void ConvertError(TInt){} void DeviceMessage(TUid,const TDesC8&){} void SendEventToClient(const TMMFEvent&){}
protected:
 void run(){CTrapCleanup *cleanup=CTrapCleanup::New();if(!cleanup){setState(4,KErrNoMemory);return;}CActiveScheduler *owned=0;
   if(!CActiveScheduler::Current()){owned=new CActiveScheduler;if(!owned){delete cleanup;setState(4,KErrNoMemory);return;}CActiveScheduler::Install(owned);}
   clock.start();TRAPD(e,timer=CPeriodic::NewL(CActive::EPriorityStandard));if(!e){timer->Start(5000,5000,TCallBack(poll,this));CActiveScheduler::Start();}else setState(4,e);
   if(timer){timer->Cancel();delete timer;timer=0;}stopDevice();if(owned){CActiveScheduler::Install(0);delete owned;}delete cleanup;
 }
public:
 DevSoundWorker():active(false),quit(false),limit(1024),streamLimit(1024),epoch(0),seenEpoch(0),loaded(0),state(0),error(0),configured(0),requested(0),actual(0),channels(1),stride(1),rate(44100),callbacks(0),underruns(0),restarts(0),events(0),lastCallback(0),gapSum(0),gapMax(0),gaps(0),device(0),timer(0),initializing(false),playing(false),retries(0),retryAt(0){}
 ~DevSoundWorker(){{QMutexLocker g(&mutex);quit=true;active=false;mixer.clear();}wait();}
 void sample(int id,const QByteArray &data){pcm[id]=data;mixer.bank(id,reinterpret_cast<const unsigned char*>(pcm[id].constData()),pcm[id].size()/2);++loaded;}
 void setActive(bool a){QMutexLocker g(&mutex);active=a;++epoch;mixer.clear();}
 void setLimit(int cap){QMutexLocker g(&mutex);limit=cap;}
 void clear(){QMutexLocker g(&mutex);mixer.clear();}
 void restoreFlight(int id,int offset){QMutexLocker g(&mutex);if(active){mixer.stop(id);mixer.play(id,false,offset);}}
 void enqueue(int id){QMutexLocker g(&mutex);if(!active)return;if(id<0)mixer.stop(-id);else{mixer.play(id,id==12||id==19);++events;}}
 QString status(){QMutexLocker g(&mutex);return QString("DevSound state %1 err %2 | %3 Hz %4ch\nConfig %5 B | request %6 B | filled %7 B\nCallbacks %8 | gap avg %9 max %10 ms\nUnderruns %11 | starts %12 | steals %13 | samples %14\nActive cap %15 B (0=full)").arg(state).arg(error).arg(rate).arg(channels).arg(configured).arg(requested).arg(actual).arg(callbacks).arg(gaps?gapSum/1000000.0/gaps:0,0,'f',1).arg(gapMax/1000000.0,0,'f',1).arg(underruns).arg(restarts).arg(mixer.steals).arg(loaded).arg(streamLimit);}
};
#endif
