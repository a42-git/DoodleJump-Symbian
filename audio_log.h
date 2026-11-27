#ifndef AUDIO_LOG_H
#define AUDIO_LOG_H
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QString>
inline bool &debugLoggingEnabled(){ static bool enabled=false; return enabled; }
static inline QString audioLogPath(){
#ifdef Q_OS_SYMBIAN
 return "C:/Data/DoodleJump.log";
#else
 return QDir::homePath()+"/DoodleJump.log";
#endif
}
static inline void audioLog(const QString &s){ if(!debugLoggingEnabled())return; QFile f(audioLogPath()); if(f.open(QIODevice::WriteOnly|QIODevice::Append)){f.write((QDateTime::currentDateTime().toString(Qt::ISODate)+" "+s+"\n").toUtf8());f.flush();} }
#endif
