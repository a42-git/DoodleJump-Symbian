#ifndef GAMEAUDIO_H
#define GAMEAUDIO_H
#include <QIODevice>
#include <QByteArray>
#include <QFile>
#include <QCoreApplication>
#include <QMutex>
#include <QMutexLocker>
#include <QString>
#include <QtGlobal>
#include "pcmixer.h"
#include "pcm_bank.h"
#include "audio_log.h"
#ifdef DEVSOUND_AUDIO
#include "devsoundworker.h"
#endif
#if !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
#include <QAudioOutput>
#include <QAudioDeviceInfo>
#include <QAudioFormat>
#endif
class GameAudio : public QIODevice {
 QMutex lock; PcmMixer mixer; QByteArray samples[31]; int channels,stride,rate,loaded,requestedBufferMs,requestedBufferBytes; unsigned events;
#if !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
 QAudioOutput *output;
#endif
#ifdef DEVSOUND_AUDIO
 DevSoundWorker *worker;
#endif
 QString reason, lastActive, sourceName;
 void loadBank(){
   if(readPcmBank(QCoreApplication::applicationDirPath()+"/doodle_assets/classic.pak",samples)){sourceName="bank";return;}
   sourceName="individual";for(int id=4;id<=24;++id)if(id!=18)samples[id]=loadSample(id);
   audioLog("PCM bank unavailable; trying individual resources");
 }
 QByteArray loadSample(int id){
   QFile f(QCoreApplication::applicationDirPath()+QString("/doodle_assets/%1.pcm").arg(id));
   if(f.open(QIODevice::ReadOnly))return f.readAll();
   f.setFileName(QString(":/audio/%1.pcm").arg(id));
   if(f.open(QIODevice::ReadOnly))return f.readAll();
   return QByteArray();
 }
public:
 GameAudio():channels(1),stride(1),rate(44100),loaded(0),requestedBufferMs(15),requestedBufferBytes(0),events(0)
#if !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
 ,output(0)
#endif
 {open(QIODevice::ReadOnly|QIODevice::Unbuffered);
#ifdef DEVSOUND_AUDIO
 worker=0;
#endif
 }
 ~GameAudio(){pauseAudio();
#ifdef DEVSOUND_AUDIO
 delete worker;
#endif
#if !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
 delete output;
#endif
 }
 bool isSequential()const{return true;}
 qint64 bytesAvailable()const{return 8192+QIODevice::bytesAvailable();}
 void load(){
#ifdef DEVSOUND_AUDIO
 if(worker)return;loadBank();worker=new DevSoundWorker;for(int id=4;id<=24;++id){if(id==18)continue;if(samples[id].isEmpty())continue;worker->sample(id,samples[id]);samples[id].clear();++loaded;}worker->start();
#elif !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
 if(output||loaded)return;
   loadBank();
   for(int id=4;id<=24;++id){
     if(id==18)continue;
     int n=samples[id].size()/2;
     if(n){
       mixer.bank(id,reinterpret_cast<const unsigned char*>(samples[id].constData()),n);
       ++loaded;
     }
   }
   if(!loaded){reason="no samples (run importer)";return;}
   QAudioDeviceInfo dev=QAudioDeviceInfo::defaultOutputDevice();QAudioFormat fmt;bool ok=false;
   for(int r=0;r<2&&!ok;++r)for(int c=1;c<=2&&!ok;++c){
     fmt.setFrequency(r?22050:44100);fmt.setChannels(c);fmt.setSampleSize(16);fmt.setCodec("audio/pcm");fmt.setByteOrder(QAudioFormat::LittleEndian);fmt.setSampleType(QAudioFormat::SignedInt);
     if(dev.isFormatSupported(fmt)){channels=c;stride=r?2:1;rate=r?22050:44100;ok=true;}
   }
   if(!ok){reason="no supported PCM format";return;}
   output=new QAudioOutput(dev,fmt);
   requestedBufferBytes=qMax(1024,rate*channels*2*requestedBufferMs/1000);
   output->setBufferSize(requestedBufferBytes);
   output->setNotifyInterval(10);
#else
 reason="disabled at build time";
#endif
 }
 void resumeAudio(){audioLog("resume audio");
#ifdef DEVSOUND_AUDIO
 if(worker)worker->setActive(true);lastActive.clear();
#elif !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
 if(output){lastActive.clear();output->start(this);}
#endif
 }
 void pauseAudio(){audioLog("pause audio");
#ifdef DEVSOUND_AUDIO
 lastActive=liveStatus();if(worker)worker->setActive(false);
#elif !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
 if(output){lastActive=liveStatus();output->stop();}
#endif
 QMutexLocker guard(&lock);mixer.clear();}
 void setLimit(int cap){
#ifdef DEVSOUND_AUDIO
 if(worker)worker->setLimit(cap);
#else
 Q_UNUSED(cap);
#endif
 }
 void clear(){
#ifdef DEVSOUND_AUDIO
 if(worker)worker->clear();
#endif
 QMutexLocker guard(&lock);mixer.clear();}
 void restoreFlight(int id,int offset){
#ifdef DEVSOUND_AUDIO
 if(worker)worker->restoreFlight(id,offset);
#else
 QMutexLocker guard(&lock);mixer.stop(id);mixer.play(id,false,offset);
#endif
 }
 void event(int id){
#ifdef DEVSOUND_AUDIO
 if(worker){worker->enqueue(id);if(id>0)++events;}
#else
 QMutexLocker guard(&lock);if(id<0)mixer.stop(-id);else{mixer.play(id,id==12||id==19);++events;}
#endif
 }
 QString status(){return lastActive.isEmpty()?liveStatus():lastActive;}
 QString liveStatus(){
#ifdef DEVSOUND_AUDIO
 return worker?worker->status()+QString(" | events %1 | PCM: %2").arg(events).arg(sourceName):QString("DevSound worker not started");
#elif !defined(NO_GAME_AUDIO) && !defined(DEVSOUND_AUDIO)
 if(output){unsigned steals;{QMutexLocker guard(&lock);steals=mixer.steals;}return QString("Audio %1 Hz %2ch | state %3 err %4\nRequested %5 ms / %6 B | actual %7 B | period %8 B\nRaw PCM samples %9\nEvents %10 | voice steals %11").arg(rate).arg(channels).arg(int(output->state())).arg(int(output->error())).arg(requestedBufferMs).arg(requestedBufferBytes).arg(output->bufferSize()).arg(output->periodSize()).arg(loaded).arg(events).arg(steals);}
#endif
 return "Audio: "+reason;
 }
protected:
 qint64 readData(char *data,qint64 maxlen){QMutexLocker guard(&lock);int n=int(maxlen>65536?65536:maxlen);n-=n%(channels*2);if(n<=0)return 0;mixer.render(reinterpret_cast<unsigned char*>(data),n,channels,stride);return n;}
 qint64 writeData(const char*,qint64){return -1;}
};
#endif
